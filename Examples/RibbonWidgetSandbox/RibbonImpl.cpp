#include "RibbonImpl.h"
#include <QAction>
#include <QApplication>
#include <QStyle>
#include <QDebug>


RibbonImpl::RibbonImpl(QToolBar* parent)
	: RibbonWidget::Ribbon(parent)
{
	Q_INIT_RESOURCE(RibbonIcons); // Init the resource file
	// Create tabs
	RibbonWidget::RibbonTab* tabSettings	= new RibbonWidget::RibbonTab("Settings", ":/icons/developerTool.png", this);
	RibbonWidget::RibbonTab* tabEdit		= new RibbonWidget::RibbonTab("Editing", ":/icons/create_new_2.png", this);

	// Create groups
	RibbonWidget::RibbonButtonGroup* groupSettings	= new RibbonWidget::RibbonButtonGroup("groupSettings", tabSettings);
	RibbonWidget::RibbonButtonGroup* groupWork		= new RibbonWidget::RibbonButtonGroup("groupWork", tabEdit);
	RibbonWidget::RibbonButtonGroup* groupEdit		= new RibbonWidget::RibbonButtonGroup("groupEdit", tabEdit);

	// Create buttons
	m_settingsButtons.settings1		= new RibbonWidget::RibbonButton("Settings 1", "Settings 1", ":/icons/engineering_1.png", true, groupSettings);
	m_settingsButtons.settingsOK	= new RibbonWidget::RibbonButton("Settings OK", "Settings OK", ":/icons/accept.png", true, groupSettings);
	m_settingsButtons.settingsCancel= new RibbonWidget::RibbonButton("Cancel", "Cancel", ":/icons/close.png", true, groupSettings);
	m_settingsButtons.settingsSave	= new RibbonWidget::RibbonButton("Settings Save", "Settings Save", ":/icons/floppy_disk.png", true, groupSettings);

	m_settingsButtons.settings1->setIconSize(QSize(40, 40));

	m_workButtons.open = new RibbonWidget::InformativeToolButton("Open", "Open", ":/icons/document.png", true, groupWork);
	m_workButtons.save = new RibbonWidget::InformativeToolButton("Save", "Save", ":/icons/floppy_disk.png", true, groupWork);

	// Buttons bound to QActions: they follow the action's text, icon, enabled and checked state,
	// and the tooltip shows the shortcut ("Undo (Ctrl+Z)")
	QAction* undoAction = new QAction(RibbonWidget::DefaultIconLoader::getIcon(":/icons/arrowCClockwise.png"), "Undo", this);
	undoAction->setShortcut(QKeySequence::Undo);
	QAction* redoAction = new QAction(RibbonWidget::DefaultIconLoader::getIcon(":/icons/arrowClockwise.png"), "Redo", this);
	redoAction->setShortcut(QKeySequence::Redo);
	redoAction->setEnabled(false);
	QAction* gridAction = new QAction(RibbonWidget::DefaultIconLoader::getIcon(":/icons/table.png"), "Grid", this);
	gridAction->setCheckable(true);

	connect(undoAction, &QAction::triggered, this, [redoAction]() {
		qDebug() << "Undo";
		redoAction->setEnabled(true);
		});
	connect(redoAction, &QAction::triggered, this, [redoAction]() {
		qDebug() << "Redo";
		redoAction->setEnabled(false);
		});
	connect(gridAction, &QAction::toggled, this, [](bool checked) {
		qDebug() << "Grid" << checked;
		});

	m_editButtons.undo = new RibbonWidget::RibbonButton(undoAction, groupEdit);
	m_editButtons.redo = new RibbonWidget::RibbonButton(redoAction, groupEdit);
	m_editButtons.grid = new RibbonWidget::RibbonButton(gridAction, groupEdit);

	m_viewButtons.view1 = new RibbonWidget::InformativeToolButton("View 1", "View 1", ":/icons/file_2.png", true, groupEdit);
	m_viewButtons.view1->setLoadingCircleColor(QColor(255, 0, 0));
	m_viewButtons.view1->enableLoadingCircle(true);

	m_viewButtons.view2 = new RibbonWidget::InformativeToolButton("View 1", "View 1", ":/icons/file_2.png", true, groupEdit);
	m_viewButtons.view2->setProgressColor(QColor(0, 255, 255));
	m_viewButtons.view2->setProgress(0.5f);
	m_viewButtons.view3 = new RibbonWidget::InformativeToolButton("View 1", "View 1", ":/icons/file_2.png", true, groupEdit);

	// Accent colour, like Office's contextual tabs
	tabEdit->setAccentColor(QColor(0, 120, 215));

	// Long labels on two lines instead of elided
	RibbonWidget::RibbonButton* simulate = new RibbonWidget::RibbonButton("Simulation starten", "Start the simulation", ":/icons/play.png", true, groupWork);
	simulate->setLabelWrap(true);
	m_workButtons.open->setLabelWrap(true);

	// Runtime palette switch: the ribbon follows it
	QAction* darkAction = new QAction(RibbonWidget::DefaultIconLoader::getIcon(":/icons/monitor_1.png"), "Dark mode", this);
	darkAction->setCheckable(true);
	connect(darkAction, &QAction::toggled, this, [](bool dark) {
		QPalette pal = QApplication::style()->standardPalette();
		if (dark)
		{
			pal.setColor(QPalette::Window, QColor(45, 45, 48));
			pal.setColor(QPalette::WindowText, QColor(240, 240, 240));
			pal.setColor(QPalette::Base, QColor(30, 30, 30));
			pal.setColor(QPalette::Text, QColor(240, 240, 240));
			pal.setColor(QPalette::Button, QColor(60, 60, 64));
			pal.setColor(QPalette::ButtonText, QColor(240, 240, 240));
			pal.setColor(QPalette::Mid, QColor(90, 90, 95));
		}
		QApplication::setPalette(pal);
		});
	new RibbonWidget::RibbonButton(darkAction, groupSettings);

	// The tabs were added to the ribbon by their constructors (parent = this)
}

RibbonImpl::SettingsButtons& RibbonImpl::settingsButtons()
{
	return m_settingsButtons;
}
RibbonImpl::WorkButtons& RibbonImpl::workButtons()
{
	return m_workButtons;
}
RibbonImpl::EditButtons& RibbonImpl::editButtons()
{
	return m_editButtons;
}
RibbonImpl::ViewButtons& RibbonImpl::viewButtons()
{
	return m_viewButtons;
}