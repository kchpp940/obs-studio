#pragma once

#include <QWidget>

class OutputPreCheck {
public:
	static const char* GetCurrentOutputPath();

	static bool IsFFmpegOutputToURL();

	static bool IsOutputPathValid();

	static bool IsLowDiskSpace();

	static bool ValidateRecordingStart(QWidget* parent, bool isFFmpegToURL);

	static bool ValidateReplayBufferStart(QWidget* parent);
};
