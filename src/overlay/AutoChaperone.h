#pragma once

#include <Eigen/Core>
#include <Eigen/Geometry>
#include <openvr.h>
#include <vector>

// Current calibration transform from the Lighthouse space to the reference
// (SLAM) tracking space, in metres. Only valid when CalCtx.validProfile is set.
Eigen::Affine3f GetCurrentBaseToRawTransform();

enum class AutoChaperoneState
{
	Unconfigured,
	Disabled,
	Ready,
	WaitingForStability,
	Aligned,
	TrackingLost,
	Error,
};

enum class AutoChaperoneError
{
	None,
	NoCalibration,
	NoSavedRoom,
	SetupUnavailable,
	ReadRoomFailed,
	NoBounds,
	InvalidRoom,
	InvalidCalibration,
	CommitFailed,
	VerifyFailed,
	SaveFailed,
	ConfigLoadFailed,
	NoBackup,
	WrongSystem, TrackingUnavailable, RoomSetupActive, RestoreFailed, UnsupportedScale,
};

struct AutoChaperoneStatus
{
	AutoChaperoneState state = AutoChaperoneState::Unconfigured;
	AutoChaperoneError error = AutoChaperoneError::None;
	bool savedRoom = false;
	bool autoApply = false;
	bool hasBackup = false;
	bool trackingLost = false;
	bool suspended = false;
	float settleSeconds = 2.0f;
	float elapsedSeconds = 0.0f;
};

namespace AutoChaperone
{
	void Load();

	bool SaveRoom();
	bool ApplyNow();
	bool RestoreBackup();

	void SetAutoApply(bool enabled);
	void SetSettleSeconds(float seconds);

	// Called after a valid calibration result. One-shot calibrations apply
	// immediately; continuous ones wait for the stability timer.
	void OnCalibrationResult(const Eigen::Affine3f& baseToRaw, bool continuous, double time);

	// Advances the continuous-calibration stability timer. Safe to call every
	// frame, including while no calibration is active.
	void Tick(double time);

	void CancelPending();
	void BeginCalibration();
	void SetRoomSetup(bool active);
	bool CaptureLegacy();
	bool ApplyLegacy();
	const AutoChaperoneStatus& Status();
}
