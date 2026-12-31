#pragma once

#include <Eigen/Core>
#include <Eigen/Geometry>
#include <algorithm>
#include <cmath>

// Pure coordinate and timing policy for Auto Chaperone. This header deliberately
// does not use OpenVR so it can be exercised by the unit tests.
namespace AutoChaperoneLogic
{
	constexpr float kApplyTranslationThresholdM = 0.05f;   // same as F-19-F
	constexpr float kApplyRotationThresholdDeg = 10.0f;    // same as F-19-F
	constexpr float kStableTranslationThresholdM = 0.01f;  // reset the timer only on real changes
	constexpr float kStableRotationThresholdDeg = 0.5f;

	inline Eigen::Affine3f SavedStandingInBase(const Eigen::Affine3f& baseToRaw,
		const Eigen::Affine3f& standingToRaw)
	{
		return baseToRaw.inverse() * standingToRaw;
	}

	inline Eigen::Affine3f ExpectedStandingToRaw(const Eigen::Affine3f& baseToRaw,
		const Eigen::Affine3f& savedStandingInBase)
	{
		return baseToRaw * savedStandingInBase;
	}

	inline float TranslationDeltaM(const Eigen::Affine3f& a, const Eigen::Affine3f& b)
	{
		return (a.translation() - b.translation()).norm();
	}

	inline float RotationDeltaDeg(const Eigen::Affine3f& a, const Eigen::Affine3f& b)
	{
		const Eigen::Matrix3f difference = a.rotation() * b.rotation().inverse();
		const Eigen::Quaternionf q(difference);
		const float w = std::abs(q.w());
		return 2.0f * std::atan2(q.vec().norm(), w) * 180.0f / static_cast<float>(EIGEN_PI);
	}

	inline bool ExceedsApplyThreshold(const Eigen::Affine3f& lastApplied,
		const Eigen::Affine3f& current)
	{
		return TranslationDeltaM(lastApplied, current) >= kApplyTranslationThresholdM ||
			RotationDeltaDeg(lastApplied, current) >= kApplyRotationThresholdDeg;
	}

	// Waits until a continuously changing candidate stays within a small band
	// for the requested duration. Tiny noise updates the candidate but does not
	// restart the timer; a real change moves the anchor and restarts it.
	class StabilityTimer
	{
	public:
		StabilityTimer() { Reset(); }

		void Reset()
		{
			m_pending = false;
			m_anchor = Eigen::Affine3f::Identity();
			m_candidate = Eigen::Affine3f::Identity();
			m_lastChangeTime = 0.0;
		}

		void Cancel()
		{
			m_pending = false;
		}

		void NoteCandidate(const Eigen::Affine3f& candidate, double time)
		{
			if (!m_pending)
			{
				m_pending = true;
				m_anchor = candidate;
				m_candidate = candidate;
				m_lastChangeTime = time;
				return;
			}

			const bool changed =
				TranslationDeltaM(m_anchor, candidate) >= kStableTranslationThresholdM ||
				RotationDeltaDeg(m_anchor, candidate) >= kStableRotationThresholdDeg;
			if (changed)
			{
				m_anchor = candidate;
				m_lastChangeTime = time;
			}
			// Always keep the newest result. At expiry we apply the newest
			// candidate, not the older anchor.
			m_candidate = candidate;
		}

		bool IsPending() const { return m_pending; }
		const Eigen::Affine3f& Candidate() const { return m_candidate; }
		double Elapsed(double time) const
		{
			if (!m_pending)
				return 0.0;
			return std::max(0.0, time - m_lastChangeTime);
		}

		bool IsReady(double time, float delaySeconds) const
		{
			return m_pending && Elapsed(time) >= std::max(0.0f, delaySeconds);
		}

	private:
		bool m_pending = false;
		Eigen::Affine3f m_anchor = Eigen::Affine3f::Identity();
		Eigen::Affine3f m_candidate = Eigen::Affine3f::Identity();
		double m_lastChangeTime = 0.0;
	};
}
