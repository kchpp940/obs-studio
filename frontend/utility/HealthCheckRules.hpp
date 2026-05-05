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

#pragma once

#include <cstdint>
#include <vector>
#include <string>

namespace HealthCheckRules {

enum class Severity {
	Info = 0,
	Warning = 1,
	Error = 2,
};

enum class CheckType {
	OutputPathWritable = 0,
	DiskSpace = 1,
	EncoderAvailable = 2,
	AudioDeviceValid = 3,
	SceneNotEmpty = 4,
};

struct CheckResult {
	CheckType type;
	Severity severity;
	bool passed;

	CheckResult(CheckType type_ = CheckType::OutputPathWritable,
		    Severity severity_ = Severity::Info, bool passed_ = true)
		: type(type_), severity(severity_), passed(passed_)
	{
	}

	bool IsBlocking() const { return severity == Severity::Error && !passed; }
};

struct OutputPathResult {
	CheckResult result;
	std::string path;

	OutputPathResult() : result(CheckType::OutputPathWritable, Severity::Info, true) {}
	OutputPathResult(CheckType type, Severity severity, bool passed, const std::string &path_ = "")
		: result(type, severity, passed), path(path_)
	{
	}
};

struct DiskSpaceResult {
	CheckResult result;
	uint64_t freeSpaceMB;
	uint64_t requiredSpaceMB;

	DiskSpaceResult()
		: result(CheckType::DiskSpace, Severity::Info, true), freeSpaceMB(0), requiredSpaceMB(0)
	{
	}
	DiskSpaceResult(CheckType type, Severity severity, bool passed, uint64_t freeMB = 0, uint64_t reqMB = 0)
		: result(type, severity, passed), freeSpaceMB(freeMB), requiredSpaceMB(reqMB)
	{
	}
};

constexpr uint64_t MBYTE = 1024ULL * 1024ULL;
constexpr uint64_t MINIMUM_SPACE_MB = 500ULL;
constexpr uint64_t MINIMUM_SPACE_BYTES = MINIMUM_SPACE_MB * MBYTE;

OutputPathResult CheckOutputPathWritable(bool pathExists, bool pathWritable, bool isFFmpegOutputToURL,
					  const std::string &path);

DiskSpaceResult CheckDiskSpace(uint64_t freeSpaceBytes, uint64_t requiredSpaceBytes, bool isFFmpegOutputToURL);

CheckResult CheckSceneNotEmpty(int visibleItemCount);

CheckResult CheckEncoderAvailable(bool encoderAvailable, bool encoderConfigured);

bool HasErrors(const std::vector<CheckResult> &results);
bool HasErrors(const std::vector<OutputPathResult> &results);
bool HasErrors(const std::vector<DiskSpaceResult> &results);

bool HasWarnings(const std::vector<CheckResult> &results);
bool HasWarnings(const std::vector<OutputPathResult> &results);
bool HasWarnings(const std::vector<DiskSpaceResult> &results);

bool AllPassed(const std::vector<CheckResult> &results);
bool AllPassed(const std::vector<OutputPathResult> &results);
bool AllPassed(const std::vector<DiskSpaceResult> &results);

bool ShouldBlockRecording(bool hasErrors);
bool ShouldBlockRecording(const std::vector<CheckResult> &results);
bool ShouldBlockRecording(const std::vector<OutputPathResult> &results);
bool ShouldBlockRecording(const std::vector<DiskSpaceResult> &results);

bool CanContinueWithWarnings(bool hasErrors, bool hasWarnings);
bool CanContinueWithWarnings(const std::vector<CheckResult> &results);
bool CanContinueWithWarnings(const std::vector<OutputPathResult> &results);
bool CanContinueWithWarnings(const std::vector<DiskSpaceResult> &results);

uint64_t GetMinimumRequiredSpace();

} // namespace HealthCheckRules
