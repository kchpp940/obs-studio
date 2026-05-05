#include "OutputPreCheck.hpp"

#include <OBSApp.hpp>
#include <qt-wrappers.hpp>

#include <obs-frontend-api.h>
#include <util/platform.h>

#include <QDir>

#define MBYTE (1024ULL * 1024ULL)
#define MBYTES_LEFT_STOP_REC 50ULL
#define MAX_BYTES_LEFT (MBYTES_LEFT_STOP_REC * MBYTE)

static config_t* GetProfileConfig()
{
	return obs_frontend_get_profile_config();
}

static const char* GetSimpleOutputPath()
{
	config_t* config = GetProfileConfig();
	return config_get_string(config, "SimpleOutput", "FilePath");
}

static const char* GetAdvancedOutputPath()
{
	config_t* config = GetProfileConfig();
	const char* recType = config_get_string(config, "AdvOut", "RecType");

	if (strcmp(recType, "FFmpeg") == 0) {
		return config_get_string(config, "AdvOut", "FFFilePath");
	} else {
		return config_get_string(config, "AdvOut", "RecFilePath");
	}
}

const char* OutputPreCheck::GetCurrentOutputPath()
{
	config_t* config = GetProfileConfig();
	const char* mode = config_get_string(config, "Output", "Mode");

	if (mode && strcmp(mode, "Advanced") == 0) {
		return GetAdvancedOutputPath();
	} else {
		return GetSimpleOutputPath();
	}
}

bool OutputPreCheck::IsFFmpegOutputToURL()
{
	config_t* config = GetProfileConfig();
	const char* mode = config_get_string(config, "Output", "Mode");

	if (mode && strcmp(mode, "Advanced") == 0) {
		const char* recType = config_get_string(config, "AdvOut", "RecType");
		if (strcmp(recType, "FFmpeg") == 0) {
			bool isLocal = config_get_bool(config, "AdvOut", "FFOutputToFile");
			if (!isLocal)
				return true;
		}
	}

	return false;
}

bool OutputPreCheck::IsOutputPathValid()
{
	if (IsFFmpegOutputToURL())
		return true;

	const char* path = GetCurrentOutputPath();
	return path && *path && QDir(path).exists();
}

bool OutputPreCheck::IsLowDiskSpace()
{
	const char* path = GetCurrentOutputPath();
	if (!path)
		return false;

	uint64_t numBytes = os_get_free_disk_space(path);
	return numBytes < MAX_BYTES_LEFT;
}

bool OutputPreCheck::ValidateRecordingStart(QWidget* parent, bool isFFmpegToURL)
{
	if (!IsOutputPathValid()) {
		blog(LOG_ERROR, "Recording stopped because of bad output path");
		OBSMessageBox::critical(parent, QTStr("Output.BadPath.Title"), QTStr("Output.BadPath.Text"));
		return false;
	}

	if (!isFFmpegToURL && IsLowDiskSpace()) {
		blog(LOG_ERROR, "Recording stopped because of low disk space");
		OBSMessageBox::critical(parent, QTStr("Output.RecordNoSpace.Title"), QTStr("Output.RecordNoSpace.Msg"));
		return false;
	}

	return true;
}

bool OutputPreCheck::ValidateReplayBufferStart(QWidget* parent)
{
	if (!IsOutputPathValid()) {
		blog(LOG_ERROR, "Recording stopped because of bad output path");
		OBSMessageBox::critical(parent, QTStr("Output.BadPath.Title"), QTStr("Output.BadPath.Text"));
		return false;
	}

	if (IsLowDiskSpace()) {
		blog(LOG_ERROR, "Recording stopped because of low disk space");
		OBSMessageBox::critical(parent, QTStr("Output.RecordNoSpace.Title"), QTStr("Output.RecordNoSpace.Msg"));
		return false;
	}

	return true;
}
