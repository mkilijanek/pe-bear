#include "UserConfigWindow.h"
#ifdef PEBEAR_WITH_UPDATER
	#include "../../updater/ReleaseClient.h"
#endif
#include <bearparser/Util.h>
#include <QtGlobal>

DirEdit::DirEdit(QWidget* parent)
	: QLineEdit(parent)
{
	connect(this, SIGNAL(textChanged(const QString &)), this, SLOT(validateDir(const QString &)) );
}

void DirEdit::validateDir(const QString &input)
{
	QDir dir(input);
	if (dir.exists() == false) {
		this->setStyleSheet("border: 2px solid red;");
	} else {
		this->setStyleSheet("");
	}
}
//-----------------------------------------------------------------------------------

UserConfigWindow::UserConfigWindow(QWidget *parent)
    : QDialog(parent), settings(NULL)
{
	setWindowTitle(tr("Configure..."));
	setMinimumWidth(270);
	setLayout(&topLayout);

	dirButton.setText("...");
	dirButton.setToolTip(tr("Open"));
	connect(&dirButton, SIGNAL(clicked()), this, SLOT(onDirChose()));
	
	QHBoxLayout *fUserDirChooseLayout = new QHBoxLayout();
	QHBoxLayout *fUserDirChooseLayout2 = new QHBoxLayout();
	QHBoxLayout *fReloadFileLayout = new QHBoxLayout();
	QHBoxLayout *fLanguageLayout = new QHBoxLayout();
	uddDirLabel.setText(tr("User Data Directory: "));
	languageLabel.setText(tr("Language"));

	fUserDirChooseLayout->addWidget(&uddDirLabel);
	fUserDirChooseLayout->addLayout(fUserDirChooseLayout2);
	fUserDirChooseLayout2->addWidget(&uddDirEdit);
	fUserDirChooseLayout2->addWidget(&dirButton);
	fLanguageLayout->addWidget(&languageLabel);
	fLanguageLayout->addWidget(&languageEdit);
	languageEdit.insertItem(0, tr("en_US (default)"));
	languageEdit.setToolTip(tr("Changing the language version requires application restart"));

	reloadFileLabel.setText(tr("Reload file on change? "));
	reloadFileStates.addItem(tr("Ignore  "), RELOAD_IGNORE);
	reloadFileStates.addItem(tr("Ask     "), RELOAD_ASK);
	reloadFileStates.addItem(tr("Reload  "), RELOAD_AUTO);
	
	fReloadFileLayout->addWidget(&reloadFileLabel);
	fReloadFileLayout->addWidget(&reloadFileStates);
	fReloadFileLayout->setSizeConstraint(QLayout::SetMaximumSize);
	
	autoSaveTagsCBox.setText(tr("Auto-save tags"));
	autoSaveTagsCBox.setToolTip(tr("If selected, all tags applied in the currently loaded PE will be saved automatically on exit."));

#ifdef PEBEAR_WITH_UPDATER
	updatesGroup.setTitle(tr("Updates"));
	autoCheckUpdatesCBox.setText(tr("Check for new versions automatically"));
	autoCheckUpdatesCBox.setToolTip(tr("Checks at most once a day, in the background."));
	autoDownloadUpdatesCBox.setText(tr("Download updates automatically"));
	autoDownloadUpdatesCBox.setToolTip(tr("Only downloads. Installing always asks first."));
	updatesNote.setText(tr("An update is never installed without your confirmation."));
	updatesNote.setWordWrap(true);
	updateRepositoryLabel.setText(tr("Release source (GitHub repository):"));
	updateRepositoryEdit.setPlaceholderText(QLatin1String(pe_bear::updater::ReleaseClient::DEFAULT_REPOSITORY));
	updateRepositoryEdit.setToolTip(tr("owner/name on GitHub. Leave empty for the default: %1")
		.arg(QLatin1String(pe_bear::updater::ReleaseClient::DEFAULT_REPOSITORY)));

	QVBoxLayout *updatesLayout = new QVBoxLayout();
	updatesLayout->addWidget(&autoCheckUpdatesCBox);
	updatesLayout->addWidget(&autoDownloadUpdatesCBox);
	updatesLayout->addWidget(&updatesNote);
	QHBoxLayout *repositoryLayout = new QHBoxLayout();
	repositoryLayout->addWidget(&updateRepositoryLabel);
	repositoryLayout->addWidget(&updateRepositoryEdit);
	updatesLayout->addLayout(repositoryLayout);
	updatesGroup.setLayout(updatesLayout);
#endif

	QHBoxLayout *buttonLayout = new QHBoxLayout();
	okButton.setText(tr("Save"));
	connect(&okButton, SIGNAL(clicked()), this, SLOT(onOkClicked()));

	cancelButton.setDefault(true);
	cancelButton.setText(tr("Cancel"));
	connect(&cancelButton, SIGNAL(clicked()), this, SLOT(hide()));

	buttonLayout->addWidget(&okButton);
	//buttonLayout->addStretch();
	buttonLayout->addWidget(&cancelButton);
    
	topLayout.addLayout(fUserDirChooseLayout);
	topLayout.addLayout(fLanguageLayout);
	topLayout.addLayout(fReloadFileLayout);
	topLayout.addWidget(&autoSaveTagsCBox);
#ifdef PEBEAR_WITH_UPDATER
	topLayout.addWidget(&updatesGroup);
#endif

	topLayout.addStretch();
	topLayout.addLayout(buttonLayout);

	uddDirEdit.setAutoFillBackground(true);
	setAutoFillBackground(true);
}

int UserConfigWindow::loadAvailableTranslations(const QString &rootDir)
{
	languageEdit.clear();
	languageEdit.insertItem(0, tr("en_US (default)"));

	int cntr = 0;
	QString dir = rootDir + QDir::separator() + MainSettings::languageDir;
	QDirIterator iter(dir, QDir::Dirs | QDir::NoDotAndDotDot);
	while(iter.hasNext()) {
		cntr++;
		QString item = iter.next();
		QFileInfo f(item);
		languageEdit.insertItem(1, f.baseName());
	}
	return cntr;
}

void UserConfigWindow::setMainSettings(MainSettings *settings)
{
	this->settings = settings;
	if (this->settings) {
		if (!loadAvailableTranslations(QCoreApplication::applicationDirPath())) {
			loadAvailableTranslations(this->settings->userDataDir());
		}
	}
	if (this->isVisible()) {
		refreshSettingsView();
	}
}

void UserConfigWindow::setReloadMode(const t_reload_mode rMode)
{
	int index = reloadFileStates.findData(rMode, Qt::UserRole);
	if ( index != -1 ) { // -1 for not found
		reloadFileStates.setCurrentIndex(index);
	}
}

t_reload_mode UserConfigWindow::getReloadMode()
{
	t_reload_mode rMode = RELOAD_ASK;
#if QT_VERSION >= 0x050000
	rMode = intToReloadMode(reloadFileStates.currentData(Qt::UserRole).toInt());
	return rMode;
#else
	int index = intToReloadMode(reloadFileStates.currentIndex());
	rMode = intToReloadMode(reloadFileStates.itemData(index,Qt::UserRole).toInt());
#endif
	return rMode;
}

int UserConfigWindow::getLanguageIndex(const QString &lang)
{
	int index = languageEdit.findText(lang);
	if (index != -1) { // -1 for not found
		return index;
	}
	return 0; // default
}

void UserConfigWindow::refreshSettingsView()
{
	if (settings == NULL) return;
	uddDirEdit.setText(settings->userDataDir());
	languageEdit.setCurrentIndex(getLanguageIndex(settings->language));
	autoSaveTagsCBox.setChecked(settings->isAutoSaveTags());
	setReloadMode(settings->isReloadOnFileChange());
#ifdef PEBEAR_WITH_UPDATER
	autoCheckUpdatesCBox.setChecked(settings->updateSettings().isAutoCheckEnabled());
	autoDownloadUpdatesCBox.setChecked(settings->updateSettings().isAutoDownloadEnabled());
	updateRepositoryEdit.setText(settings->updateSettings().repository());
#endif
}

void UserConfigWindow::onOkClicked()
{
	QString fName = uddDirEdit.text();
	bool langChanged = false;
	const int prevLangIndx = getLanguageIndex(settings->language);
	const int currLangIndx = getLanguageIndex(languageEdit.currentText());
	if (prevLangIndx != currLangIndx) {
		langChanged = true;
	}
	this->settings->language = languageEdit.currentText();
	this->settings->setUserDataDir(fName);
	this->settings->setAutoSaveTags(autoSaveTagsCBox.isChecked());

	const t_reload_mode rMode = getReloadMode();
	this->settings->setReloadOnFileChange(rMode);
#ifdef PEBEAR_WITH_UPDATER
	this->settings->updateSettings().setAutoCheckEnabled(autoCheckUpdatesCBox.isChecked());
	this->settings->updateSettings().setAutoDownloadEnabled(autoDownloadUpdatesCBox.isChecked());
	if (!this->settings->updateSettings().setRepository(updateRepositoryEdit.text())) {
		/* Kept as it was: a source that cannot be asked is worse than the one in use. */
		QMessageBox::warning(this, tr("Release source"),
			tr("\"%1\" is not a GitHub repository name (owner/name). The previous setting was kept.")
				.arg(updateRepositoryEdit.text().trimmed()));
		updateRepositoryEdit.setText(this->settings->updateSettings().repository());
	}
#endif
	this->settings->writePersistent();
	this->hide();
	if (langChanged) {
		QMessageBox::information(this, tr("Language Changed"),
			tr("The language of the interface has changed.") + "\n"
			+ tr("The changes will be applied on application restart"),
			QMessageBox::Ok);
	}
}

void UserConfigWindow::onDirChose()
{
	QFileDialog dialog;
	dialog.setFileMode(QFileDialog::Directory);
	dialog.setOption(QFileDialog::ShowDirsOnly, true);
	dialog.setDirectory(settings->userDataDir());
	if (dialog.exec()) {
		QDir dir = dialog.directory();
		QString fName = dir.absolutePath();
		if (fName.length() > 0) {
			uddDirEdit.setText(fName);
			if (!loadAvailableTranslations(QCoreApplication::applicationDirPath())) {
				loadAvailableTranslations(fName);
			}
		}
	}
}
