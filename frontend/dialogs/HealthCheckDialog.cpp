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

#include "HealthCheckDialog.hpp"

#include <qt-wrappers.hpp>

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QLabel>
#include <QTreeWidget>
#include <QHeaderView>
#include <QStyle>
#include <QApplication>

#include "moc_HealthCheckDialog.cpp"

HealthCheckDialog::HealthCheckDialog(QWidget *parent)
	: QDialog(parent),
	  dialogResult(Result::Cancel),
	  resultsTree(nullptr),
	  summaryLabel(nullptr),
	  summaryIconLabel(nullptr),
	  continueButton(nullptr),
	  cancelButton(nullptr),
	  startButton(nullptr),
	  hasErrors(false),
	  hasWarnings(false),
	  allPassed(true)
{
	SetupUI();
}

HealthCheckDialog::~HealthCheckDialog() {}

void HealthCheckDialog::SetupUI()
{
	setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
	setWindowTitle(QTStr("HealthCheck.Dialog.Title"));
	resize(600, 450);

	QVBoxLayout *mainLayout = new QVBoxLayout(this);

	QHBoxLayout *summaryLayout = new QHBoxLayout();

	summaryIconLabel = new QLabel();
	summaryIconLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
	summaryLayout->addWidget(summaryIconLabel);

	summaryLabel = new QLabel();
	summaryLabel->setWordWrap(true);
	QFont font = summaryLabel->font();
	font.setBold(true);
	font.setPointSize(font.pointSize() + 1);
	summaryLabel->setFont(font);
	summaryLayout->addWidget(summaryLabel, 1);

	mainLayout->addLayout(summaryLayout);

	QLabel *resultsTitle = new QLabel(QTStr("HealthCheck.Dialog.ResultsTitle"));
	mainLayout->addWidget(resultsTitle);

	resultsTree = new QTreeWidget();
	resultsTree->setColumnCount(2);
	resultsTree->setHeaderLabels({QTStr("HealthCheck.Dialog.Column.Check"),
				       QTStr("HealthCheck.Dialog.Column.Status")});
	resultsTree->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
	resultsTree->header()->setSectionResizeMode(1, QHeaderView::Stretch);
	resultsTree->setRootIsDecorated(false);
	resultsTree->setAlternatingRowColors(true);
	connect(resultsTree, &QTreeWidget::itemClicked, this, &HealthCheckDialog::OnItemClicked);

	mainLayout->addWidget(resultsTree, 1);

	QLabel *hintLabel = new QLabel(QTStr("HealthCheck.Dialog.Hint"));
	hintLabel->setStyleSheet("color: gray; font-size: smaller;");
	mainLayout->addWidget(hintLabel);

	QDialogButtonBox *buttonBox = new QDialogButtonBox();

	continueButton = new QPushButton(QTStr("HealthCheck.Dialog.Continue"));
	continueButton->setIcon(QApplication::style()->standardIcon(QStyle::SP_MediaPlay));
	connect(continueButton, &QPushButton::clicked, this, &HealthCheckDialog::OnContinueClicked);
	buttonBox->addButton(continueButton, QDialogButtonBox::ActionRole);

	startButton = new QPushButton(QTStr("HealthCheck.Dialog.StartRecording"));
	startButton->setIcon(QApplication::style()->standardIcon(QStyle::SP_MediaPlay));
	startButton->setDefault(true);
	connect(startButton, &QPushButton::clicked, this, &HealthCheckDialog::OnStartRecordingClicked);
	buttonBox->addButton(startButton, QDialogButtonBox::AcceptRole);

	cancelButton = new QPushButton(QTStr("Cancel"));
	cancelButton->setIcon(QApplication::style()->standardIcon(QStyle::SP_DialogCancelButton));
	connect(cancelButton, &QPushButton::clicked, this, &HealthCheckDialog::OnCancelClicked);
	buttonBox->addButton(cancelButton, QDialogButtonBox::RejectRole);

	mainLayout->addWidget(buttonBox);
}

void HealthCheckDialog::SetResults(const HealthCheckResults &results_)
{
	results = results_;
	hasErrors = results.HasErrors();
	hasWarnings = results.HasWarnings();
	allPassed = results.AllPassed();

	resultsTree->clear();

	for (const auto &result : results.results) {
		QTreeWidgetItem *item = new QTreeWidgetItem();

		item->setIcon(0, GetSeverityIcon(result.severity));
		item->setText(0, result.name);

		QString statusText;
		if (result.passed) {
			statusText = QTStr("HealthCheck.Dialog.Status.Passed");
		} else {
			statusText = result.description;
		}
		item->setText(1, statusText);

		if (!result.passed && !result.suggestion.isEmpty()) {
			item->setData(1, Qt::UserRole, result.suggestion);
			item->setToolTip(1, result.suggestion);
		}

		QColor textColor;
		if (result.passed) {
			textColor = QColor(0, 128, 0);
		} else if (result.severity == HealthCheckSeverity::Error) {
			textColor = QColor(200, 0, 0);
		} else {
			textColor = QColor(200, 150, 0);
		}
		item->setForeground(0, textColor);
		item->setForeground(1, textColor);

		resultsTree->addTopLevelItem(item);
	}

	UpdateSummary();

	startButton->setVisible(allPassed);
	continueButton->setVisible(!allPassed && !hasErrors);
	cancelButton->setVisible(true);

	if (hasErrors) {
		startButton->setEnabled(false);
		continueButton->setEnabled(false);
	}
}

void HealthCheckDialog::UpdateSummary()
{
	QStyle *style = QApplication::style();
	QIcon icon;
	QString text;

	if (hasErrors) {
		icon = style->standardIcon(QStyle::SP_MessageBoxCritical);
		text = QTStr("HealthCheck.Dialog.Summary.Errors");
	} else if (hasWarnings) {
		icon = style->standardIcon(QStyle::SP_MessageBoxWarning);
		text = QTStr("HealthCheck.Dialog.Summary.Warnings");
	} else {
		icon = style->standardIcon(QStyle::SP_MessageBoxInformation);
		text = QTStr("HealthCheck.Dialog.Summary.OK");
	}

	int iconSize = style->pixelMetric(QStyle::PM_MessageBoxIconSize);
	summaryIconLabel->setPixmap(icon.pixmap(iconSize, iconSize));
	summaryLabel->setText(text);
}

QIcon HealthCheckDialog::GetSeverityIcon(HealthCheckSeverity severity)
{
	QStyle *style = QApplication::style();

	switch (severity) {
	case HealthCheckSeverity::Error:
		return style->standardIcon(QStyle::SP_MessageBoxCritical);
	case HealthCheckSeverity::Warning:
		return style->standardIcon(QStyle::SP_MessageBoxWarning);
	case HealthCheckSeverity::Info:
	default:
		return style->standardIcon(QStyle::SP_MessageBoxInformation);
	}
}

QString HealthCheckDialog::GetSeverityText(HealthCheckSeverity severity)
{
	switch (severity) {
	case HealthCheckSeverity::Error:
		return QTStr("HealthCheck.Dialog.Severity.Error");
	case HealthCheckSeverity::Warning:
		return QTStr("HealthCheck.Dialog.Severity.Warning");
	case HealthCheckSeverity::Info:
	default:
		return QTStr("HealthCheck.Dialog.Severity.Info");
	}
}

void HealthCheckDialog::OnContinueClicked()
{
	dialogResult = Result::Continue;
	accept();
}

void HealthCheckDialog::OnCancelClicked()
{
	dialogResult = Result::Cancel;
	reject();
}

void HealthCheckDialog::OnStartRecordingClicked()
{
	dialogResult = Result::StartRecording;
	accept();
}

void HealthCheckDialog::OnItemClicked(QTreeWidgetItem *item, int column)
{
	(void)column;

	if (!item)
		return;

	QString suggestion = item->data(1, Qt::UserRole).toString();
	if (!suggestion.isEmpty()) {
		// Could show a detailed message box here
	}
}
