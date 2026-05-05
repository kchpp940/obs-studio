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

#include "HealthChecker.hpp"
#include "HealthCheckRules.hpp"
#include <widgets/OBSBasic.hpp>
#include <OBSApp.hpp>
#include <util/config-file.h>
#include <util/platform.h>
#include <obs.h>
#include <QDir>
#include <QTemporaryFile>

extern bool EncoderAvailable(const char *encoder);

HealthChecker::HealthChecker() {}

HealthCheckResults HealthChecker::RunAllChecks()
{
	HealthCheckResults results;

	results.AddResult(CheckOutputPathWritable());
	results.AddResult(CheckDiskSpace());
	results.AddResult(CheckEncoderAvailable());
	results.AddResult(CheckAudioDeviceValid());
	results.AddResult(CheckSceneNotEmpty());

	return results;
}

const char *HealthChecker::GetCurrentOutputPath()
{
	OBSBasic *main = OBSBasic::Get();
	if (!main)
		return nullptr;

	return main->GetCurrentOutputPath();
}

bool HealthChecker::IsPathWritable(const QString &path)
{
	if (path.isEmpty())
		return false;

	QDir dir(path);
	if (!dir.exists())
		return false;

	QTemporaryFile testFile(path + "/obs_write_test_XXXXXX.tmp");
	if (testFile.open()) {
		testFile.close();
		testFile.remove();
		return true;
	}

	return false;
}

HealthCheckResult HealthChecker::CheckOutputPathWritable()
{
	OBSBasic *main = OBSBasic::Get();
	if (!main) {
		return HealthCheckResult(HealthCheckType::OutputPathWritable, HealthCheckSeverity::Warning, false,
					  QTStr("HealthCheck.OutputPath.Title"),
					  QTStr("HealthCheck.OutputPath.CannotCheck"),
					  QTStr("HealthCheck.OutputPath.CannotCheck.Suggestion"));
	}

	if (main->IsFFmpegOutputToURL()) {
		return HealthCheckResult(HealthCheckType::OutputPathWritable, HealthCheckSeverity::Info, true,
					  QTStr("HealthCheck.OutputPath.Title"),
					  QTStr("HealthCheck.OutputPath.FFmpegURL"));
	}

	const char *path = GetCurrentOutputPath();
	std::string pathStr = path ? path : "";
	bool pathExists = path && *path && QDir(QString::fromUtf8(path)).exists();
	bool pathWritable = path && *path && IsPathWritable(QString::fromUtf8(path));

	HealthCheckRules::OutputPathResult ruleResult = HealthCheckRules::CheckOutputPathWritable(
		pathExists, pathWritable, main->IsFFmpegOutputToURL(), pathStr);

	HealthCheckSeverity severity = HealthCheckSeverity::Info;
	switch (ruleResult.result.severity) {
	case HealthCheckRules::Severity::Info:
		severity = HealthCheckSeverity::Info;
		break;
	case HealthCheckRules::Severity::Warning:
		severity = HealthCheckSeverity::Warning;
		break;
	case HealthCheckRules::Severity::Error:
		severity = HealthCheckSeverity::Error;
		break;
	}

	QString qPath = QString::fromStdString(ruleResult.path);

	if (!ruleResult.result.passed) {
		if (ruleResult.path.empty() && pathStr.empty()) {
			return HealthCheckResult(HealthCheckType::OutputPathWritable, severity, false,
						  QTStr("HealthCheck.OutputPath.Title"),
						  QTStr("HealthCheck.OutputPath.NotSet"),
						  QTStr("HealthCheck.OutputPath.NotSet.Suggestion"));
		} else if (!pathExists) {
			return HealthCheckResult(HealthCheckType::OutputPathWritable, severity, false,
						  QTStr("HealthCheck.OutputPath.Title"),
						  QTStr("HealthCheck.OutputPath.NotExist").arg(qPath),
						  QTStr("HealthCheck.OutputPath.NotExist.Suggestion"));
		} else {
			return HealthCheckResult(HealthCheckType::OutputPathWritable, severity, false,
						  QTStr("HealthCheck.OutputPath.Title"),
						  QTStr("HealthCheck.OutputPath.NotWritable").arg(qPath),
						  QTStr("HealthCheck.OutputPath.NotWritable.Suggestion"));
		}
	}

	return HealthCheckResult(HealthCheckType::OutputPathWritable, HealthCheckSeverity::Info, true,
				  QTStr("HealthCheck.OutputPath.Title"), QTStr("HealthCheck.OutputPath.OK"));
}

uint64_t HealthChecker::GetMinimumRequiredSpace()
{
	return HealthCheckRules::GetMinimumRequiredSpace();
}

HealthCheckResult HealthChecker::CheckDiskSpace()
{
	OBSBasic *main = OBSBasic::Get();
	if (!main) {
		return HealthCheckResult(HealthCheckType::DiskSpace, HealthCheckSeverity::Warning, false,
					  QTStr("HealthCheck.DiskSpace.Title"), QTStr("HealthCheck.DiskSpace.NoPath"),
					  QTStr("HealthCheck.DiskSpace.NoPath.Suggestion"));
	}

	if (main->IsFFmpegOutputToURL()) {
		return HealthCheckResult(HealthCheckType::DiskSpace, HealthCheckSeverity::Info, true,
					  QTStr("HealthCheck.DiskSpace.Title"),
					  QTStr("HealthCheck.DiskSpace.FFmpegURL"));
	}

	const char *path = GetCurrentOutputPath();
	uint64_t freeSpace = path && *path ? os_get_free_disk_space(path) : 0;
	uint64_t required = GetMinimumRequiredSpace();

	HealthCheckRules::DiskSpaceResult ruleResult = HealthCheckRules::CheckDiskSpace(
		freeSpace, required, main->IsFFmpegOutputToURL());

	HealthCheckSeverity severity = HealthCheckSeverity::Info;
	switch (ruleResult.result.severity) {
	case HealthCheckRules::Severity::Info:
		severity = HealthCheckSeverity::Info;
		break;
	case HealthCheckRules::Severity::Warning:
		severity = HealthCheckSeverity::Warning;
		break;
	case HealthCheckRules::Severity::Error:
		severity = HealthCheckSeverity::Error;
		break;
	}

	if (!ruleResult.result.passed) {
		if (freeSpace == 0) {
			return HealthCheckResult(HealthCheckType::DiskSpace, severity, false,
						  QTStr("HealthCheck.DiskSpace.Title"),
						  QTStr("HealthCheck.DiskSpace.CannotCheck"),
						  QTStr("HealthCheck.DiskSpace.CannotCheck.Suggestion"));
		} else {
			QString freeMB = QString::number(ruleResult.freeSpaceMB);
			QString requiredMB = QString::number(ruleResult.requiredSpaceMB);

			return HealthCheckResult(
				HealthCheckType::DiskSpace, severity, false,
				QTStr("HealthCheck.DiskSpace.Title"),
				QTStr("HealthCheck.DiskSpace.Low").arg(freeMB).arg(requiredMB),
				QTStr("HealthCheck.DiskSpace.Low.Suggestion"));
		}
	}

	QString freeMB = QString::number(ruleResult.freeSpaceMB);
	return HealthCheckResult(HealthCheckType::DiskSpace, HealthCheckSeverity::Info, true,
				  QTStr("HealthCheck.DiskSpace.Title"),
				  QTStr("HealthCheck.DiskSpace.OK").arg(freeMB));
}

QString HealthChecker::GetEncoderId()
{
	OBSBasic *main = OBSBasic::Get();
	if (!main)
		return QString();

	config_t *config = main->Config();
	if (!config)
		return QString();

	const char *mode = config_get_string(config, "Output", "Mode");
	bool isAdvanced = mode && strcmp(mode, "Advanced") == 0;

	if (isAdvanced) {
		const char *recType = config_get_string(config, "AdvOut", "RecType");
		if (recType && strcmp(recType, "FFmpeg") == 0) {
			return "ffmpeg_output";
		} else {
			const char *encoder = config_get_string(config, "AdvOut", "RecEncoder");
			if (encoder && strcmp(encoder, "none") != 0) {
				return QString::fromUtf8(encoder);
			}
			const char *streamEncoder = config_get_string(config, "AdvOut", "Encoder");
			if (streamEncoder) {
				return QString::fromUtf8(streamEncoder);
			}
		}
	} else {
		const char *recQuality = config_get_string(config, "SimpleOutput", "RecQuality");
		if (recQuality && strcmp(recQuality, "Lossless") == 0) {
			return "ffmpeg_output";
		} else if (recQuality && strcmp(recQuality, "Stream") == 0) {
			const char *encoder = config_get_string(config, "SimpleOutput", "StreamEncoder");
			if (encoder) {
				return QString::fromUtf8(encoder);
			}
		} else {
			const char *encoder = config_get_string(config, "SimpleOutput", "RecEncoder");
			if (encoder) {
				return QString::fromUtf8(encoder);
			}
		}
	}

	return QString();
}

HealthCheckResult HealthChecker::CheckEncoderAvailable()
{
	QString encoderId = GetEncoderId();

	if (encoderId.isEmpty()) {
		return HealthCheckResult(HealthCheckType::EncoderAvailable, HealthCheckSeverity::Warning, false,
					  QTStr("HealthCheck.Encoder.Title"), QTStr("HealthCheck.Encoder.NotConfigured"),
					  QTStr("HealthCheck.Encoder.NotConfigured.Suggestion"));
	}

	bool encoderAvailable = true;
	QString encoderDisplayName = encoderId;

	if (encoderId == "x264" || encoderId == "x264_lowcpu") {
		encoderAvailable = EncoderAvailable("obs_x264");
		encoderDisplayName = "x264 (Software)";
	} else if (encoderId == "nvenc") {
		encoderAvailable = EncoderAvailable("obs_nvenc_h264_tex") || EncoderAvailable("ffmpeg_nvenc");
		encoderDisplayName = "NVIDIA NVENC";
	} else if (encoderId == "qsv" || encoderId == "qsv_av1") {
		const char *qsvEncoder = (encoderId == "qsv") ? "obs_qsv11_v2" : "obs_qsv11_av1";
		encoderAvailable = EncoderAvailable(qsvEncoder);
		encoderDisplayName = "Intel Quick Sync";
	} else if (encoderId == "amd" || encoderId == "amd_hevc" || encoderId == "amd_av1") {
		const char *amdEncoder = nullptr;
		if (encoderId == "amd") {
			amdEncoder = "h264_texture_amf";
			encoderDisplayName = "AMD AMF (H.264)";
		} else if (encoderId == "amd_hevc") {
			amdEncoder = "h265_texture_amf";
			encoderDisplayName = "AMD AMF (HEVC)";
		} else {
			amdEncoder = "av1_texture_amf";
			encoderDisplayName = "AMD AMF (AV1)";
		}
		encoderAvailable = EncoderAvailable(amdEncoder);
	} else if (encoderId == "apple_h264" || encoderId == "apple_hevc") {
		const char *appleEncoder = (encoderId == "apple_h264")
							? "com.apple.videotoolbox.videoencoder.ave.avc"
							: "com.apple.videotoolbox.videoencoder.ave.hevc";
		encoderDisplayName = (encoderId == "apple_h264") ? "Apple VT (H.264)" : "Apple VT (HEVC)";
		encoderAvailable = EncoderAvailable(appleEncoder);
	}

	HealthCheckRules::CheckResult ruleResult = HealthCheckRules::CheckEncoderAvailable(
		encoderAvailable, true);

	HealthCheckSeverity severity = HealthCheckSeverity::Info;
	switch (ruleResult.severity) {
	case HealthCheckRules::Severity::Info:
		severity = HealthCheckSeverity::Info;
		break;
	case HealthCheckRules::Severity::Warning:
		severity = HealthCheckSeverity::Warning;
		break;
	case HealthCheckRules::Severity::Error:
		severity = HealthCheckSeverity::Error;
		break;
	}

	if (!ruleResult.passed) {
		return HealthCheckResult(
			HealthCheckType::EncoderAvailable, severity, false,
			QTStr("HealthCheck.Encoder.Title"),
			QTStr("HealthCheck.Encoder.NotAvailable").arg(encoderDisplayName),
			QTStr("HealthCheck.Encoder.NotAvailable.Suggestion").arg(encoderDisplayName));
	}

	return HealthCheckResult(HealthCheckType::EncoderAvailable, HealthCheckSeverity::Info, true,
				  QTStr("HealthCheck.Encoder.Title"), QTStr("HealthCheck.Encoder.OK"));
}

struct AudioSourceCheckContext {
	int validCount;
	int invalidCount;
	QStringList invalidSources;
};

static bool CheckAudioSourceEnum(void *param, obs_source_t *source)
{
	AudioSourceCheckContext *ctx = static_cast<AudioSourceCheckContext *>(param);

	if (!source)
		return true;

	uint32_t flags = obs_source_get_output_flags(source);
	if ((flags & OBS_SOURCE_AUDIO) == 0)
		return true;

	enum obs_source_type type = obs_source_get_type(source);
	if (type != OBS_SOURCE_TYPE_INPUT)
		return true;

	uint32_t sourceFlags = obs_source_get_flags(source);
	bool isMuted = (sourceFlags & OBS_SOURCE_FLAG_MUTED) != 0;

	if (isMuted) {
		ctx->validCount++;
		return true;
	}

	const char *id = obs_source_get_id(source);
	if (id && (strcmp(id, "wasapi_input_capture") == 0 || strcmp(id, "wasapi_output_capture") == 0 ||
		   strcmp(id, "coreaudio_input_capture") == 0 || strcmp(id, "coreaudio_output_capture") == 0 ||
		   strcmp(id, "pulse_input_capture") == 0 || strcmp(id, "pulse_output_capture") == 0 ||
		   strcmp(id, "alsa_input_capture") == 0 || strcmp(id, "jack_output_capture") == 0)) {

		OBSDataAutoRelease settings = obs_source_get_settings(source);
		const char *deviceId = obs_data_get_string(settings, "device_id");

		if (deviceId && strcmp(deviceId, "default") != 0) {
			bool deviceAvailable = false;

			obs_properties_t *props = obs_source_properties(source);
			if (props) {
				obs_property_t *deviceProp = obs_properties_get(props, "device_id");
				if (deviceProp) {
					size_t count = obs_property_list_item_count(deviceProp);
					for (size_t i = 0; i < count; i++) {
						const char *val = obs_property_list_item_string(deviceProp, i);
						if (val && strcmp(val, deviceId) == 0) {
							deviceAvailable = true;
							break;
						}
					}
				}
				obs_properties_destroy(props);
			}

			if (!deviceAvailable) {
				ctx->invalidCount++;
				const char *name = obs_source_get_name(source);
				if (name) {
					ctx->invalidSources << QString::fromUtf8(name);
				}
				return true;
			}
		}
	}

	ctx->validCount++;
	return true;
}

bool HealthChecker::CheckAudioSourceValid(obs_source_t *source)
{
	(void)source;
	return true;
}

HealthCheckResult HealthChecker::CheckAudioDeviceValid()
{
	AudioSourceCheckContext ctx = {0, 0, QStringList()};

	obs_enum_sources(CheckAudioSourceEnum, &ctx);

	std::vector<std::string> invalidSources;
	for (const auto &s : ctx.invalidSources) {
		invalidSources.push_back(s.toStdString());
	}

	if (ctx.invalidCount > 0) {
		QString invalidList = ctx.invalidSources.join(", ");
		return HealthCheckResult(
			HealthCheckType::AudioDeviceValid, HealthCheckSeverity::Warning, false,
			QTStr("HealthCheck.AudioDevice.Title"),
			QTStr("HealthCheck.AudioDevice.Invalid").arg(invalidList),
			QTStr("HealthCheck.AudioDevice.Invalid.Suggestion"));
	}

	if (ctx.validCount == 0) {
		return HealthCheckResult(HealthCheckType::AudioDeviceValid, HealthCheckSeverity::Info, true,
					  QTStr("HealthCheck.AudioDevice.Title"),
					  QTStr("HealthCheck.AudioDevice.NoAudioSources"));
	}

	return HealthCheckResult(HealthCheckType::AudioDeviceValid, HealthCheckSeverity::Info, true,
				  QTStr("HealthCheck.AudioDevice.Title"),
				  QTStr("HealthCheck.AudioDevice.OK").arg(ctx.validCount));
}

struct SceneItemCountContext {
	int count;
};

static bool CountSceneItemEnum(void *param, obs_sceneitem_t *item)
{
	SceneItemCountContext *ctx = static_cast<SceneItemCountContext *>(param);

	if (item) {
		obs_source_t *source = obs_sceneitem_get_source(item);
		if (source) {
			bool visible = obs_sceneitem_visible(item);
			if (visible) {
				ctx->count++;
			}
		}
	}
	return true;
}

int HealthChecker::CountSceneItems()
{
	obs_source_t *programSource = obs_get_output_source(0);
	if (!programSource)
		return 0;

	OBSSourceAutoRelease sourceAutoRelease = programSource;

	enum obs_source_type type = obs_source_get_type(programSource);
	if (type != OBS_SOURCE_TYPE_SCENE)
		return 0;

	obs_scene_t *scene = obs_scene_from_source(programSource);
	if (!scene)
		return 0;

	SceneItemCountContext ctx = {0};
	obs_scene_enum_items(scene, CountSceneItemEnum, &ctx);

	return ctx.count;
}

HealthCheckResult HealthChecker::CheckSceneNotEmpty()
{
	int itemCount = CountSceneItems();

	HealthCheckRules::CheckResult ruleResult = HealthCheckRules::CheckSceneNotEmpty(itemCount);

	HealthCheckSeverity severity = HealthCheckSeverity::Info;
	switch (ruleResult.severity) {
	case HealthCheckRules::Severity::Info:
		severity = HealthCheckSeverity::Info;
		break;
	case HealthCheckRules::Severity::Warning:
		severity = HealthCheckSeverity::Warning;
		break;
	case HealthCheckRules::Severity::Error:
		severity = HealthCheckSeverity::Error;
		break;
	}

	if (!ruleResult.passed) {
		return HealthCheckResult(HealthCheckType::SceneNotEmpty, severity, false,
					  QTStr("HealthCheck.Scene.Title"), QTStr("HealthCheck.Scene.Empty"),
					  QTStr("HealthCheck.Scene.Empty.Suggestion"));
	}

	return HealthCheckResult(HealthCheckType::SceneNotEmpty, HealthCheckSeverity::Info, true,
				  QTStr("HealthCheck.Scene.Title"),
				  QTStr("HealthCheck.Scene.OK").arg(itemCount));
}
