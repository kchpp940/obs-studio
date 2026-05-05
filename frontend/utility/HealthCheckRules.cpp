/******************************************************************************
    Copyright (C) 2023 by OBS Studio Contributors

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 2 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
******************************************************************************/

#include "HealthCheckRules.hpp"

namespace HealthCheckRules {

OutputPathResult CheckOutputPathWritable(bool pathExists, bool pathWritable, bool isFFmpegOutputToURL,
					  const std::string &path)
{
	if (isFFmpegOutputToURL) {
		return OutputPathResult(CheckType::OutputPathWritable, Severity::Info, true, "");
	}

	if (path.empty()) {
		return OutputPathResult(CheckType::OutputPathWritable, Severity::Error, false, "");
	}

	if (!pathExists) {
		return OutputPathResult(CheckType::OutputPathWritable, Severity::Error, false, path);
	}

	if (!pathWritable) {
		return OutputPathResult(CheckType::OutputPathWritable, Severity::Error, false, path);
	}

	return OutputPathResult(CheckType::OutputPathWritable, Severity::Info, true, path);
}

DiskSpaceResult CheckDiskSpace(uint64_t freeSpaceBytes, uint64_t requiredSpaceBytes, bool isFFmpegOutputToURL)
{
	if (isFFmpegOutputToURL) {
		return DiskSpaceResult(CheckType::DiskSpace, Severity::Info, true, freeSpaceBytes / MBYTE,
					requiredSpaceBytes / MBYTE);
	}

	if (freeSpaceBytes == 0) {
		return DiskSpaceResult(CheckType::DiskSpace, Severity::Error, false, 0, requiredSpaceBytes / MBYTE);
	}

	if (freeSpaceBytes < requiredSpaceBytes) {
		return DiskSpaceResult(CheckType::DiskSpace, Severity::Error, false, freeSpaceBytes / MBYTE,
					requiredSpaceBytes / MBYTE);
	}

	return DiskSpaceResult(CheckType::DiskSpace, Severity::Info, true, freeSpaceBytes / MBYTE,
				requiredSpaceBytes / MBYTE);
}

CheckResult CheckSceneNotEmpty(int visibleItemCount)
{
	if (visibleItemCount == 0) {
		return CheckResult(CheckType::SceneNotEmpty, Severity::Warning, false);
	}

	return CheckResult(CheckType::SceneNotEmpty, Severity::Info, true);
}

CheckResult CheckEncoderAvailable(bool encoderAvailable, bool encoderConfigured)
{
	if (!encoderConfigured) {
		return CheckResult(CheckType::EncoderAvailable, Severity::Warning, false);
	}

	if (!encoderAvailable) {
		return CheckResult(CheckType::EncoderAvailable, Severity::Error, false);
	}

	return CheckResult(CheckType::EncoderAvailable, Severity::Info, true);
}

bool HasErrors(const std::vector<CheckResult> &results)
{
	for (const auto &result : results) {
		if (result.IsBlocking())
			return true;
	}
	return false;
}

bool HasErrors(const std::vector<OutputPathResult> &results)
{
	for (const auto &result : results) {
		if (result.result.IsBlocking())
			return true;
	}
	return false;
}

bool HasErrors(const std::vector<DiskSpaceResult> &results)
{
	for (const auto &result : results) {
		if (result.result.IsBlocking())
			return true;
	}
	return false;
}

bool HasWarnings(const std::vector<CheckResult> &results)
{
	for (const auto &result : results) {
		if (result.severity == Severity::Warning && !result.passed)
			return true;
	}
	return false;
}

bool HasWarnings(const std::vector<OutputPathResult> &results)
{
	for (const auto &result : results) {
		if (result.result.severity == Severity::Warning && !result.result.passed)
			return true;
	}
	return false;
}

bool HasWarnings(const std::vector<DiskSpaceResult> &results)
{
	for (const auto &result : results) {
		if (result.result.severity == Severity::Warning && !result.result.passed)
			return true;
	}
	return false;
}

bool AllPassed(const std::vector<CheckResult> &results)
{
	for (const auto &result : results) {
		if (!result.passed)
			return false;
	}
	return true;
}

bool AllPassed(const std::vector<OutputPathResult> &results)
{
	for (const auto &result : results) {
		if (!result.result.passed)
			return false;
	}
	return true;
}

bool AllPassed(const std::vector<DiskSpaceResult> &results)
{
	for (const auto &result : results) {
		if (!result.result.passed)
			return false;
	}
	return true;
}

bool ShouldBlockRecording(bool hasErrors)
{
	return hasErrors;
}

bool ShouldBlockRecording(const std::vector<CheckResult> &results)
{
	return HasErrors(results);
}

bool ShouldBlockRecording(const std::vector<OutputPathResult> &results)
{
	return HasErrors(results);
}

bool ShouldBlockRecording(const std::vector<DiskSpaceResult> &results)
{
	return HasErrors(results);
}

bool CanContinueWithWarnings(bool hasErrors, bool hasWarnings)
{
	return !hasErrors && hasWarnings;
}

bool CanContinueWithWarnings(const std::vector<CheckResult> &results)
{
	return !HasErrors(results) && HasWarnings(results);
}

bool CanContinueWithWarnings(const std::vector<OutputPathResult> &results)
{
	return !HasErrors(results) && HasWarnings(results);
}

bool CanContinueWithWarnings(const std::vector<DiskSpaceResult> &results)
{
	return !HasErrors(results) && HasWarnings(results);
}

uint64_t GetMinimumRequiredSpace()
{
	return MINIMUM_SPACE_BYTES;
}

} // namespace HealthCheckRules
