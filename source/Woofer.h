#pragma once

#include "Audio.h"
#include "Controls.h"
#include "Driver.h"
#include "Profile.h"

#include <FFGLSDK.h>
// After FFGLSDK.h, which is where FFUInt32 comes from.
#include "StoatworksAboutParams.h"

#include <atomic>
#include <vector>

namespace woofer
{

/**
    The plugin: `SW Woofer`, the clip printed on a loudspeaker the music
    drives. Each frame: the host clock; earshot's audio, as volts at 32 kHz;
    the driver integrated through every sample; the profile table for each
    exposure instant; one fragment pass to the host.

    The host index is the ParamId (Controls.h).
*/
class WooferPlugin : public CFFGLPlugin
{
public:
	WooferPlugin();

	FFResult InitGL( const FFGLViewportStruct* viewport ) override;
	FFResult ProcessOpenGL( ProcessOpenGLStruct* input ) override;
	FFResult DeInitGL() override;

	FFResult SetFloatParameter( unsigned int index, float value ) override;
	float GetFloatParameter( unsigned int index ) override;
	char* GetTextParameter( unsigned int index ) override;
	/// The base class's stub fails, and a failed default deletes the instance
	/// -- so without this no real host can load the plugin.
	FFResult SetTextParameter( unsigned int index, const char* value ) override;
	FFResult SetTime( double time ) override;
	/// The host's audio engine rate: the axis of its FFT buffer (earshot's
	/// AGENTS.md, "Resolume's 64 bins, measured"). Arena sends 48000. Kept
	/// here and handed to earshot on the render thread, in Advance.
	void SetSampleRate( unsigned int rate ) override;

	//-------------------------------------------------------------------
	// For the harness. Nothing in the plugin's own operation calls these.
	//-------------------------------------------------------------------
	DriverModel& ModelForTest()
	{
		return model;
	}
	Profile& ProfileForTest()
	{
		return profile;
	}
	AudioInput& AudioForTest()
	{
		return audio;
	}
	/// Audio as if from a device: earshot's feed(), interleaved floats.
	void FeedForTest( const float* interleaved, int frames, int rate, int channels )
	{
		audio.Feed( interleaved, frames, rate, channels );
	}
	/// One frame's audio and integration with no GL: the physics checks.
	/// `hostSeconds` stands in for the settled host clock.
	void AdvanceForTest( double hostSeconds, double dt );
	/// The volts the last frame integrated (DriverModel::kTapRate).
	const std::vector< float >& VoltsForTest() const
	{
		return volts;
	}
	/// The negative controls: the model's and the profile's.
	void SetPerturbForTest( const Perturb& p, const ProfileSettings& flags );
	void SetHooksForTest( int bits )
	{
		hooks = bits;
	}
	void SetResetOnResizeForTest( bool on )
	{
		resetOnResize = on;
	}
	void SetClockScaleForTest( double scale )
	{
		clockScale = scale;
	}
	/// The clock as settled: 1 seconds, 0.001 milliseconds, 0 not yet.
	double ClockScale() const
	{
		return clockScale;
	}
	double HostNow() const
	{
		return now;
	}
	/// The lamp's centre in pixels from the bottom left, at the last frame.
	double LampX() const
	{
		return lampPixelX;
	}
	double LampY() const
	{
		return lampPixelY;
	}
	/// Microseconds the last frame spent integrating the driver and building
	/// the profile table (the CPU's share).
	double IntegrateMicros() const
	{
		return integrateMicros;
	}
	double TableMicros() const
	{
		return tableMicros;
	}
	double AudioMicros() const
	{
		return audioMicros;
	}
	int RowsLastFrame() const
	{
		return rows;
	}
	int SamplesLastFrame() const
	{
		return static_cast< int >( volts.size() );
	}
	/// What InitGL does to the device menu, without GL: the process's list
	/// (made now if there is none yet) into this instance's menu.
	void TakeDeviceListForTest()
	{
		refreshDeviceMenu( false );
	}
	/// The governor's GPU budget, seconds a frame (0: off), and a cost per
	/// pixel per exposure row to use instead of the measured one (< 0: measure).
	void SetFrameBudgetForTest( double seconds )
	{
		frameBudget = seconds;
	}
	void SetRowCostForTest( double seconds )
	{
		rowCostOverride = seconds;
	}
	/// The governor's estimate of one pixel-row's GPU time, s (0 until measured).
	double RowCost() const;
	/// The coarse buffer's divisor at the last frame (1: drawn at full size).
	int ScaleLastFrame() const
	{
		return scale;
	}
	/// The exposure rows and the divisor the governor allows for a
	/// `width` x `height` frame that wants `want` rows.
	void Plan( int width, int height, int want, int& outRows, int& outScale ) const;

private:
	void refreshDeviceMenu( bool fresh );
	void pushDeviceMenu();
	void collectTimings();
	bool ensureCoarse( int width, int height );
	void UpdateClock();
	void ApplySettings();
	void Advance( double dt );
	void Lamp( int width, int height, float colour[ 4 ], float pos[ 2 ] );
	GLint where( const char* name );

	float params[ PT_COUNT ] = {};

	AudioInput audio;
	DriverModel model;
	Profile profile;
	Perturb perturb;
	ProfileSettings profileFlags;
	int perturbGeneration = 0, appliedGeneration = -1;
	DriverSettings appliedDriver;
	ProfileSettings appliedProfile;
	bool configured = false;

	std::vector< float > volts;
	std::vector< float > table;///< Bins x 8 floats x kRows

	ffglex::FFGLShader shader;
	GLuint vao = 0, tableTexture = 0;
	std::vector< std::pair< const char*, GLint > > uniformCache;

	// The clock (ferrofluid's vote on seconds or milliseconds, fountain's patience).
	double hostTime     = -1.0;
	double clockScale   = 0.0;
	double lastRawTime  = -1.0;
	double lastWallTime = -1.0;
	double wallStart    = -1.0;
	int secondsVotes    = 0;
	int millisVotes     = 0;
	int clockSamples    = 0;
	bool settledJump    = false;
	double now          = 0.0;
	double lastNow      = -1.0;
	/// SetSampleRate's, 0 until the host sends one. Atomic: a host may call
	/// SetSampleRate from another thread than the frame's. (The SDK's own
	/// `sampleRate` member is never initialised: read this one.)
	std::atomic< unsigned int > hostRate { 0 };

	bool rescanHeld   = false;
	int hooks         = 0;
	bool resetOnResize = false;
	int lastWidth = 0, lastHeight = 0;
	int rows = 1;
	int scale = 1;

	/// The governor. Every pixel inside the cone runs the lit shading once per
	/// exposure row (16 at the default 8 ms Exposure): on a GPU 2.7 ms a frame
	/// at 4K, on Apple's software renderer 1.7 s a frame at 1080p and ~7 s at
	/// 4K, which stalls the host. GL_TIME_ELAPSED around the draw, read back
	/// only once the result is available (never waited for), gives the cost
	/// of a pixel-row; a frame draws at most the budget's worth (1/60 s of GPU
	/// time) -- fewer exposure rows first, never fewer than one, then a coarse
	/// buffer (a divisor of up to kMaxScale each way) blitted up to the host's.
	/// Until a reading exists at most kUnmeasuredWork pixel-rows. The estimate
	/// is the median of the last three readings, so one slow frame on a real
	/// GPU cannot throttle it; a GPU that keeps up is never limited.
	static constexpr int kTimerQueries = 4;
	static constexpr int kCostWindow   = 3;
	static constexpr int kMaxScale     = 4;
	static constexpr double kUnmeasuredWork = 2.0 * 1920.0 * 1080.0;
	GLuint timerQueries[ kTimerQueries ] = {};
	double timerWork[ kTimerQueries ]    = {};///< > 0: in flight, for that many pixel-rows
	int nextTimer       = 0;
	bool timersUsable   = false;
	int hostTimedFrames = 0;///< frames in a row the host's own GL_TIME_ELAPSED kept ours out
	double costReadings[ kCostWindow ] = {};
	int costCount = 0, costNext = 0;
	double rowCost         = 0.0;///< median of the readings, s per pixel-row
	double frameBudget     = 1.0 / 60.0;
	double rowCostOverride = -1.0;
	GLuint coarseFBO = 0, coarseTexture = 0;
	int coarseWidth = 0, coarseHeight = 0;
	bool coarseBroken = false;///< incomplete once: full size until the next InitGL

	double lampPixelX = 0.0, lampPixelY = 0.0;
	double integrateMicros = 0.0, tableMicros = 0.0, audioMicros = 0.0;
};

} // namespace woofer
