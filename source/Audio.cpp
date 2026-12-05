#include "Audio.h"

#include "Diag.h"
#include "Driver.h"

#include <earshot/testing.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <mutex>

namespace woofer
{
namespace
{
BackendFactory g_factory = nullptr;

/// The capture devices, listed once per process and again on each Rescan.
/// Listing talks to the OS (CoreAudio: ~150 ms for a process's first list),
/// so it is done where nothing races it: the first InitGL (Refresh), Rescan,
/// never a constructor. Arena 7.29 deinitialises a plugin on another thread
/// while it instantiates the next, and the SDK's instantiateGL reads its
/// prototype again after the constructor returns, so a slow constructor is
/// overtaken (eidophone: EXC_BAD_ACCESS in instantiateGL, 2026-12-05, from
/// the first instance's 146 ms list); InitGL runs after that last read. And
/// never on a thread of its own: Arena's scan constructs, deinitialises and
/// dlcloses at once, and a thread inside CoreAudio then deadlocks dyld's
/// loader lock or runs code from an unloaded image.
std::mutex g_devicesLock;
bool g_devicesListed = false;
std::vector< earshot::DeviceInfo > g_devices;
std::atomic< uint32_t > g_devicesGeneration { 0 };///< bumped by every list published; 0 = none yet
std::atomic< int > g_listings { 0 };

/// The fallback's bands: edges in Hz. Resolume's 64 linear bins are 375 Hz
/// each at 48 kHz (Arena 7.29.0, measured): the first band takes 180/375 of
/// bin 0, the second the rest of bin 0 above 200 Hz, bin 1 and 50/375 of
/// bin 2, and so on, each bin shared by overlap (earshot 0.1.1).
constexpr float kBandEdges[ 5 ] = { 20.0f, 200.0f, 800.0f, 3200.0f, 12800.0f };
constexpr int kBands            = 4;
/// Most samples one frame takes from the tap (a second); older ones go.
constexpr int kMaxPull = DriverModel::kTapRate;
/// The fallback's longest frame, in seconds.
constexpr double kMaxFallbackStep = 0.25;

/// WOOFER_NO_DEVICES=1: never ask the OS for its devices (verify.sh sets it
/// for oxbow, so no step of verification talks to CoreAudio at all).
bool devicesDisabled()
{
	const char* v = std::getenv( "WOOFER_NO_DEVICES" );
	return v != nullptr && *v != '\0' && std::strcmp( v, "0" ) != 0;
}

/// The OS's list now (or the harness's backend's, or none). Blocks: never
/// from a constructor.
std::vector< earshot::DeviceInfo > listNow()
{
	++g_listings;
	if( g_factory != nullptr )
	{
		//A throwaway backend of the harness's kind: it lists, it opens nothing.
		if( auto lister = g_factory() )
			return lister->enumerate();
		return {};
	}
	if( devicesDisabled() )
		return {};
	return earshot::listDevices();
}

/// Make `devices` the process's list.
void publish( std::vector< earshot::DeviceInfo > devices )
{
	std::lock_guard< std::mutex > guard( g_devicesLock );
	g_devices       = std::move( devices );
	g_devicesListed = true;
	g_devicesGeneration.fetch_add( 1, std::memory_order_release );
}

/// The process's list, if there is one yet; `generation` is the one it is.
bool cachedDevices( std::vector< earshot::DeviceInfo >& devices, uint32_t& generation )
{
	std::lock_guard< std::mutex > guard( g_devicesLock );
	generation = g_devicesGeneration.load( std::memory_order_acquire );
	if( !g_devicesListed )
		return false;
	devices = g_devices;
	return true;
}

std::string missingName( float value )
{
	return "(device " + std::to_string( static_cast< long >( value ) ) + " not present)";
}

earshot::Config makeConfig()
{
	earshot::Config c;
	c.maxChannels = 2;
	c.tapRate     = DriverModel::kTapRate;
	c.bandCount   = kBands;
	for( int i = 0; i <= kBands; ++i )
		c.bandEdges[ i ] = kBandEdges[ i ];
	return c;
}
} // namespace

void AudioInput::SetBackendFactoryForTest( BackendFactory factory )
{
	std::lock_guard< std::mutex > guard( g_devicesLock );
	g_factory       = factory;
	g_devicesListed = false;
	g_devices.clear();
}

int AudioInput::ListingsForTest()
{
	return g_listings.load();
}

AudioInput::AudioInput()
{
	//No Engine (0.3 ms of allocation; see eng()), no tap buffers (Pull sizes
	//them), no list: the process's if there is one yet. Nothing here lists,
	//blocks, writes or logs.
	fill( false );
}

AudioInput::~AudioInput() = default;

earshot::Engine& AudioInput::eng() const
{
	if( !engine )
	{
		if( g_factory != nullptr )
			engine = std::make_unique< earshot::Engine >( makeConfig(), g_factory() );
		else
			engine = std::make_unique< earshot::Engine >( makeConfig() );
		if( !engine->ok() )
			diag::error( "earshot could not allocate: the cone will not move" );
	}
	return *engine;
}

void AudioInput::Refresh( bool fresh )
{
	bool listed = false;
	if( !fresh )
	{
		std::lock_guard< std::mutex > guard( g_devicesLock );
		listed = g_devicesListed;
	}
	//Outside the lock: a constructor's fill() never waits on the OS.
	if( fresh || !listed )
		publish( listNow() );
	fill( true );
}

bool AudioInput::Poll()
{
	if( g_devicesGeneration.load( std::memory_order_acquire ) == menuGeneration )
		return false;
	fill( true );
	return true;
}

void AudioInput::fill( bool log )
{
	std::vector< earshot::DeviceInfo > devices;
	menuListed = cachedDevices( devices, menuGeneration );
	slots.clear();
	slots.push_back( { kHostFftLabel, "", 0.0f } );
	slots.push_back( { kDefaultLabel, earshot::kDefaultDevice, earshot::deviceKey( earshot::kDefaultDevice ) } );
	for( const earshot::DeviceInfo& d : devices )
	{
		if( static_cast< int >( slots.size() ) >= kInputSlots )
			break;
		const float key = earshot::deviceKey( d.name.c_str() );
		seen[ key ]     = d.name;
		slots.push_back( { d.name.substr( 0, 30 ), d.name, key } );
	}
	while( static_cast< int >( slots.size() ) < kInputSlots )
		slots.push_back( { kEmptySlot, "", 0.0f } );
	if( menuByIndex )
		for( size_t i = 0; i < slots.size(); ++i )
			slots[ i ].value = static_cast< float >( i );
	if( log && menuListed )
		diag::info( "audio inputs: " + std::to_string( devices.size() ) + " device(s) listed" );

	//A device key the host set before the list came (a composition's value,
	//set as the instance is made): open it by name now, or say Missing as
	//Select would have.
	if( pendingKey && menuListed )
	{
		pendingKey       = false;
		const auto known = seen.find( applied );
		requested        = known != seen.end() ? known->second : missingName( applied );
		feeding          = false;
		eng().selectDevice( requested.c_str() );
		if( log )
			diag::info( "audio input: " + requested );
	}
}

void AudioInput::Select( float value )
{
	if( value == applied )
		return;
	applied    = value;
	feeding    = false;// any select ends a feed
	pendingKey = false;
	std::string name;
	if( menuByIndex )
	{
		const int index = std::clamp( static_cast< int >( std::lround( value ) ), 0, static_cast< int >( slots.size() ) - 1 );
		name            = slots[ static_cast< size_t >( index ) ].name;
	}
	else if( value == 0.0f )
		name.clear();
	else if( value == earshot::deviceKey( earshot::kDefaultDevice ) )
		name = earshot::kDefaultDevice;
	else
	{
		const auto known = seen.find( value );
		//A key with no device met in this process: ask for a name that cannot
		//match, so earshot says Missing (never the default). Rescan resolves it
		//once the device is back. Before the process's first list it is not
		//known to be missing: the host FFT until the list comes, then fill()
		//opens it or says Missing.
		if( known != seen.end() )
			name = known->second;
		else if( menuListed )
			name = missingName( value );
		else
			pendingKey = true;
	}
	requested = name;
	eng().selectDevice( name.c_str() );
	if( pendingKey )
		diag::info( "audio input: key " + std::to_string( static_cast< long >( value ) ) + ", the host FFT until the device list is in" );
	else
		diag::info( "audio input: " + ( name.empty() ? std::string( "host FFT" ) : name ) );
}

void AudioInput::SetHostRate( unsigned int rate )
{
	if( ignoreHostRate || rate < 8000 || rate > 768000 || rate == hostRate )
		return;
	hostRate = rate;
	diag::info( "host audio at " + std::to_string( rate ) + " Hz: Resolume's FFT bins are " + std::to_string( rate / 128u ) + " Hz each" );
}

const earshot::Frame& AudioInput::Frame() const
{
	return eng().frame();
}

earshot::CaptureState AudioInput::State() const
{
	return eng().captureState();
}

void AudioInput::Feed( const float* interleaved, int frames, int rate, int channels )
{
	if( !feeding )
	{
		eng().feedBegin( rate, channels );
		feeding = true;
	}
	eng().feed( interleaved, frames );
}

int AudioInput::Pull( double hostSeconds, double dt, const float* bins, int binCount, Channel channel, FftLaw law, double volts,
                      std::vector< float >& out )
{
	//The law and the host's rate in ONE configure: earshot applies a pending
	//config at the next update and config() is the applied one, so two
	//configures in a frame would leave only the second.
	if( static_cast< int >( law ) != appliedLaw || hostRate != appliedRate )
	{
		earshot::Config c       = eng().config();
		const bool power        = law == FftLaw::LinearPower || law == FftLaw::LogPower;
		const bool logarithmic  = law == FftLaw::LogMagnitude || law == FftLaw::LogPower;
		c.hostBins.value        = power ? earshot::HostBins::Value::Power : earshot::HostBins::Value::Magnitude;
		c.hostBins.layout       = logarithmic ? earshot::HostBins::Layout::Log : earshot::HostBins::Layout::Linear;
		if( hostRate != 0 )
			c.hostBins.sampleRate = static_cast< double >( hostRate );
		eng().configure( c );
		appliedLaw  = static_cast< int >( law );
		appliedRate = hostRate;
	}

	const earshot::Frame& f = eng().update( hostSeconds, bins, binCount );
	out.clear();
	if( left.empty() )
	{
		//Here, not in the constructor: 256 KB a constructor need not touch.
		left.assign( kMaxPull, 0.0f );
		right.assign( kMaxPull, 0.0f );
	}
	lastFromDevice = f.source == earshot::Source::Device;

	if( lastFromDevice || fallbackFromTap )
	{
		//The real path: every tap sample since the last frame, once. If more
		//than a second queued (a stalled host), the oldest are dropped.
		int n = eng().readTap( left.data(), right.data(), kMaxPull );
		while( f.tapAvailable > 0 && n == kMaxPull )
		{
			const int more = eng().readTap( left.data(), right.data(), kMaxPull );
			if( more <= 0 )
				break;
			n = more;
		}
		out.resize( static_cast< size_t >( n ) );
		for( int k = 0; k < n; ++k )
		{
			const float s = channel == Channel::Left ? left[ k ] : channel == Channel::Right ? right[ k ] : 0.5f * ( left[ k ] + right[ k ] );
			out[ static_cast< size_t >( k ) ] = static_cast< float >( s * volts );
		}
		if( lastFromDevice )
		{
			std::fill( std::begin( prevLevel ), std::end( prevLevel ), 0.0 );
			return n;
		}
	}

	//The host FFT, or nothing: the host clock says how many samples.
	carry += std::clamp( dt, 0.0, kMaxFallbackStep ) * DriverModel::kTapRate;
	const int n = static_cast< int >( std::floor( carry ) );
	carry -= n;
	if( fallbackFromTap )
		return static_cast< int >( out.size() );
	out.assign( static_cast< size_t >( n ), 0.0f );
	if( f.source != earshot::Source::Host )
	{
		std::fill( std::begin( prevLevel ), std::end( prevLevel ), 0.0 );
		return n;
	}
	//No time passed (Resolume draws each instant two or more times, with
	//SetTime repeating): nothing moves, and each band keeps the level its next
	//ramp starts from. Zeroing it here made every repeated draw restart the
	//next frame's sines from silence (wftest --repeat).
	if( n <= 0 )
		return n;
	for( int b = 0; b < std::min( kBands, f.bandCount ); ++b )
	{
		const double hz    = std::sqrt( static_cast< double >( kBandEdges[ b ] ) * kBandEdges[ b + 1 ] );
		const double step  = 2.0 * kPi * hz / DriverModel::kTapRate;
		const double level = std::clamp( static_cast< double >( f.bands[ b ].level ), 0.0, 1.0 );
		for( int k = 0; k < n; ++k )
		{
			const double amp = prevLevel[ b ] + ( level - prevLevel[ b ] ) * ( k + 1.0 ) / n;
			out[ static_cast< size_t >( k ) ] += static_cast< float >( amp * std::sin( phase[ b ] ) * volts );
			phase[ b ] += step;
		}
		phase[ b ] = std::fmod( phase[ b ], 2.0 * kPi );
		prevLevel[ b ] = level;
	}
	return n;
}

} // namespace woofer
