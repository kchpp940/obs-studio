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

#include <QString>
#include <QVector>
#include <obs.hpp>

enum class HealthCheckSeverity {
	Info,
	Warning,
	Error,
};

enum class HealthCheckType {
	OutputPathWritable,
	DiskSpace,
	EncoderAvailable,
	AudioDeviceValid,
	SceneNotEmpty,
};

struct HealthCheckResult {
	HealthCheckType type;
	HealthCheckSeverity severity;
	bool passed;
	QString name;
	QString description;
	QString suggestion;

	HealthCheckResult(HealthCheckType type_, HealthCheckSeverity severity_, bool passed_, const QString &name_,
			  const QString &description_, const QString &suggestion_ = QString())
		: type(type_), severity(severity_), passed(passed_), name(name_), description(description_),
		  suggestion(suggestion_)
	{
	}

	bool IsBlocking() const { return severity == HealthCheckSeverity::Error && !passed; }
};

class HealthCheckResults {
public:
	QVector<HealthCheckResult> results;

	void AddResult(const HealthCheckResult &result) { results.append(result); }

	bool HasErrors() const
	{
		for (const auto &result : results) {
			if (result.IsBlocking())
				return true;
		}
		return false;
	}

	bool HasWarnings() const
	{
		for (const auto &result : results) {
			if (result.severity == HealthCheckSeverity::Warning && !result.passed)
				return true;
		}
		return false;
	}

	bool AllPassed() const
	{
		for (const auto &result : results) {
			if (!result.passed)
				return false;
		}
		return true;
	}

	void Clear() { results.clear(); }
};

class HealthChecker {
public:
	HealthChecker();

	HealthCheckResults RunAllChecks();

	HealthCheckResult CheckOutputPathWritable();
	HealthCheckResult CheckDiskSpace();
	HealthCheckResult CheckEncoderAvailable();
	HealthCheckResult CheckAudioDeviceValid();
	HealthCheckResult CheckSceneNotEmpty();

private:
	const char *GetCurrentOutputPath();
	bool IsPathWritable(const QString &path);
	uint64_t GetMinimumRequiredSpace();
	bool CheckAudioSourceValid(obs_source_t *source);
	int CountSceneItems();
	QString GetEncoderId();
};
