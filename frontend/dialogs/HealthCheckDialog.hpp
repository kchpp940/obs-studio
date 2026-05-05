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

#include <utility/HealthChecker.hpp>

#include <QDialog>
#include <QVector>
#include <QIcon>

class QLabel;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

class HealthCheckDialog : public QDialog {
	Q_OBJECT

public:
	enum class Result {
		Cancel,
		Continue,
		StartRecording,
	};

	explicit HealthCheckDialog(QWidget *parent = nullptr);
	~HealthCheckDialog() override;

	void SetResults(const HealthCheckResults &results);
	Result GetDialogResult() const { return dialogResult; }

private slots:
	void OnContinueClicked();
	void OnCancelClicked();
	void OnStartRecordingClicked();
	void OnItemClicked(QTreeWidgetItem *item, int column);

private:
	void SetupUI();
	void UpdateSummary();
	QIcon GetSeverityIcon(HealthCheckSeverity severity);
	QString GetSeverityText(HealthCheckSeverity severity);

	HealthCheckResults results;
	Result dialogResult;

	QTreeWidget *resultsTree;
	QLabel *summaryLabel;
	QLabel *summaryIconLabel;
	QPushButton *continueButton;
	QPushButton *cancelButton;
	QPushButton *startButton;

	bool hasErrors;
	bool hasWarnings;
	bool allPassed;
};
