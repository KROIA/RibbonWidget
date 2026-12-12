#include "RibbonStructure/Ribbon.h"
#include "RibbonStructure/RibbonTab.h"
#include <QApplication>
#include <QLayout>
#include <QDebug>

#include <QFrame>

namespace RibbonWidget
{
	Ribbon::Ribbon(QToolBar* parent)
		: QObject(parent)
		, m_parent(parent)
	{
		setup();
	}
	Ribbon::Ribbon(const std::vector<RibbonTab*>& tabs, QToolBar* parent)
		: QObject(parent)
		, m_parent(parent)
	{
		setup();
		for (auto tab : tabs)
		{
			addTab(tab);
		}
	}
	Ribbon::~Ribbon()
	{
		// m_tabWidget is null if the toolbar has already deleted it
		if (m_tabWidget)
		{
			m_tabWidget->disconnect(this);
			delete m_tabWidget;
		}
	}


	void Ribbon::addTab(RibbonTab* tab)
	{
		if (!tab || !m_tabWidget || m_tabWidget->indexOf(tab) != -1)
			return;
		m_tabWidget->addTab(tab, tab->getIcon(), tab->getTitle());
		connect(tab, &RibbonTab::titleChanged, this, &Ribbon::onTabTitleChanged);
		connect(tab, &RibbonTab::iconChanged, this, &Ribbon::onTabIconChanged);
		connect(this, &Ribbon::orientationChanged, tab, &RibbonTab::onOrientationChanged);
	}
	void Ribbon::removeTab(RibbonTab* tab)
	{
		if (!tab || !m_tabWidget)
			return;
		int index = m_tabWidget->indexOf(tab);
		if (index == -1)
			return;
		disconnect(tab, &RibbonTab::titleChanged, this, &Ribbon::onTabTitleChanged);
		disconnect(tab, &RibbonTab::iconChanged, this, &Ribbon::onTabIconChanged);
		disconnect(this, &Ribbon::orientationChanged, tab, &RibbonTab::onOrientationChanged);
		if (index == m_tabWidget->currentIndex())
			selectVisibleNeighbour(index);
		m_tabWidget->removeTab(index);
		tab->setParent(nullptr);
		updateCurrentTab();
	}
	void Ribbon::setTabVisible(RibbonTab* tab, bool visible)
	{
		if (!tab || !m_tabWidget)
			return;
		int index = m_tabWidget->indexOf(tab);
		if (index == -1)
			return;
		// Move the selection away first, so a hidden tab never stays current
		if (!visible && index == m_tabWidget->currentIndex())
			selectVisibleNeighbour(index);
		m_tabWidget->setTabVisible(index, visible);
		updateCurrentTab();
	}
	bool Ribbon::isTabVisible(const RibbonTab* tab) const
	{
		if (!tab || !m_tabWidget)
			return false;
		int index = m_tabWidget->indexOf(const_cast<RibbonTab*>(tab));
		return index != -1 && m_tabWidget->isTabVisible(index);
	}
	void Ribbon::setCurrentTab(RibbonTab* tab)
	{
		if (!tab || !m_tabWidget)
			return;
		int index = m_tabWidget->indexOf(tab);
		if (index == -1 || !m_tabWidget->isTabVisible(index))
			return;
		m_tabWidget->setCurrentIndex(index);
	}
	RibbonTab* Ribbon::currentTab() const
	{
		if (!m_tabWidget)
			return nullptr;
		int index = m_tabWidget->currentIndex();
		if (index == -1 || !m_tabWidget->isTabVisible(index))
			return nullptr;
		return qobject_cast<RibbonTab*>(m_tabWidget->widget(index));
	}
	QTabWidget* Ribbon::getTabWidget()
	{
		return m_tabWidget.data();
	}
	const QTabWidget* Ribbon::getTabWidget() const
	{
		return m_tabWidget.data();
	}
	QTabBar* Ribbon::getTabBar() const
	{
		return m_tabWidget ? m_tabWidget->tabBar() : nullptr;
	}

	void Ribbon::selectVisibleNeighbour(int index)
	{
		const int count = m_tabWidget->count();
		for (int i = index + 1; i < count; ++i)
		{
			if (m_tabWidget->isTabVisible(i))
			{
				m_tabWidget->setCurrentIndex(i);
				return;
			}
		}
		for (int i = index - 1; i >= 0; --i)
		{
			if (m_tabWidget->isTabVisible(i))
			{
				m_tabWidget->setCurrentIndex(i);
				return;
			}
		}
	}
	void Ribbon::updateCurrentTab()
	{
		RibbonTab* tab = currentTab();
		if (tab == m_currentTab)
			return;
		m_currentTab = tab;
		emit currentTabChanged(tab);
	}

	void Ribbon::setup()
	{
		//QLayout* layout = nullptr;

		//if(m_tabWidget.parentWidget())
		//	layout = m_tabWidget.parentWidget()->layout();
		//if (!layout)
		//	layout = new QVBoxLayout;
		//layout->setContentsMargins(0, 0, 0, 0);
		//m_tabWidget.parentWidget()->setLayout(layout);
		//layout->addWidget(&m_tabWidget);

		// Creating a horizontal line using QFrame
		//QFrame* horizontalLine = new QFrame();
		//horizontalLine->setFrameShape(QFrame::HLine);
		//horizontalLine->setFrameShadow(QFrame::Sunken);

		//layout->addWidget(horizontalLine);

		
		//m_tabWidget.setMinimumHeight(100);
		//if (m_tabWidget.parentWidget())
		//{
		//	m_tabWidget.parentWidget()->setFixedHeight(130);
		//}

		m_tabWidget = new QTabWidget;
		connect(m_tabWidget, &QTabWidget::currentChanged, this, &Ribbon::updateCurrentTab);

		if (m_parent)
		{
			// The toolbar takes ownership of the tab widget
			m_parent->addWidget(m_tabWidget);

			connect(m_parent, &QToolBar::orientationChanged,
				this, [this](Qt::Orientation o) {
					if (!m_tabWidget)
						return;
					if (o == Qt::Horizontal)
					{
						m_tabWidget->setTabPosition(QTabWidget::North);
						//qDebug() << "Now horizontal";
					}
					else
					{
						m_tabWidget->setTabPosition(QTabWidget::West);
						//qDebug() << "Now vertical";
					}
					emit orientationChanged(o);
				});
		}


		// Note: the order in which the background/palette/stylesheet functions are
		// called does matter. Should be same as in Qt designer.
		m_tabWidget->setAutoFillBackground(true);
		m_tabWidget->installEventFilter(this);
		// Qt does not always pass an application palette change on to a child widget with a
		// style sheet, so listen to the application too (GH #4)
		if (qApp)
			qApp->installEventFilter(this);
		applyColors();
	}

	bool Ribbon::eventFilter(QObject* watched, QEvent* event)
	{
		const bool fromTabWidget = watched == m_tabWidget
			&& (event->type() == QEvent::PaletteChange || event->type() == QEvent::ApplicationPaletteChange);
		const bool fromApp = watched == qApp && event->type() == QEvent::ApplicationPaletteChange;
		if (fromTabWidget || fromApp)
		{
			// GH #4: a widget with a style sheet keeps the palette it had when the style sheet was
			// set, so the application palette does not reach it. Deferred, to run after Qt has
			// handled the event: re-resolve the palette (unless the application set one of its
			// own on the tab widget), then rebuild the colors from it.
			// The reset sends another PaletteChange; applyColors() then finds the same style sheet.
			if (!m_colorsPending)
			{
				m_colorsPending = true;
				QMetaObject::invokeMethod(this, [this]() {
					m_colorsPending = false;
					if (!m_tabWidget)
						return;
					if (!m_tabWidget->testAttribute(Qt::WA_SetPalette))
						m_tabWidget->setPalette(QPalette());
					applyColors();
					}, Qt::QueuedConnection);
			}
		}
		return QObject::eventFilter(watched, event);
	}

	void Ribbon::applyColors()
	{
		if (!m_tabWidget)
			return;
		const QPalette pal = m_tabWidget->palette();
		const QColor bg = pal.color(QPalette::Window);
		const QColor mid = pal.color(QPalette::Mid);
		const QColor hl = pal.color(QPalette::Highlight);
		// Hover: 25% highlight, 75% window
		const QColor hover = QColor(
			(hl.red() + 3 * bg.red()) / 4,
			(hl.green() + 3 * bg.green()) / 4,
			(hl.blue() + 3 * bg.blue()) / 4);

		const QString styleSheetText = QString(
			"QTabWidget::pane {"
			"  border-top: 1px solid %2;"
			"  position: absolute;"
			"  top: -1px;"
			"}"
			""
			"QTabBar::tab {"
			"  padding-top: 5px;"
			"  padding-bottom: 5px;"
			"  padding-left: 10px;"
			"  padding-right: 10px;"
			"  margin-top: 1px;"
			"}"
			""
			"QTabBar::tab::!selected {"
			"  border-bottom: 1px solid %2;"
			"  background-color: %1;"
			"}"
			""
			"QTabBar::tab:selected {"
			"  background-color: %1;"
			"  border-top: 1px solid %2;"
			"  border-right: 1px solid %2;"
			"  border-left: 1px solid %2;"
			"  border-bottom: 1px solid %1;"
			"}"
			""
			"QTabBar::tab:hover"
			"{"
			"  background-color: %3;"
			"}"
			""
			"QTabBar::tab:selected:hover {"
			"  background-color: %1;"
			"}"
		).arg(bg.name(), mid.name(), hover.name());

		if (styleSheetText == m_tabWidget->styleSheet())
			return;
		// Re-polishing puts back the palette saved at the previous polish:
		// keep a palette the application set on the tab widget itself
		const bool ownPalette = m_tabWidget->testAttribute(Qt::WA_SetPalette);
		m_tabWidget->setStyleSheet(styleSheetText);
		if (ownPalette)
			m_tabWidget->setPalette(pal);
	}

	void Ribbon::onTabTitleChanged(const QString& title)
	{
		RibbonTab* tab = qobject_cast<RibbonTab*>(sender());
		if (!tab || !m_tabWidget)
			return;
		int index = m_tabWidget->indexOf(tab);
		m_tabWidget->setTabText(index, title);
	}
	void Ribbon::onTabIconChanged(const QIcon& icon)
	{
		RibbonTab* tab = qobject_cast<RibbonTab*>(sender());
		if (!tab || !m_tabWidget)
			return;
		int index = m_tabWidget->indexOf(tab);
		m_tabWidget->setTabIcon(index, icon);
	}

	/*
	void Ribbon::addTab(const QString& tabName)
	{
		// Note: superclass QTabWidget also has a function addTab()
		RibbonTab* ribbonTab = new RibbonTab;
		QTabWidget::addTab(ribbonTab, tabName);
	}

	void Ribbon::addTab(const QIcon& tabIcon, const QString& tabName)
	{
		// Note: superclass QTabWidget also has a function addTab()
		RibbonTab* ribbonTab = new RibbonTab;
		QTabWidget::addTab(ribbonTab, tabIcon, tabName);
	}

	void Ribbon::removeTab(const QString& tabName)
	{
		// Find Ribbon tab
		for (int i = 0; i < count(); i++)
		{
			if (tabText(i).toLower() == tabName.toLower())
			{
				// Remove tab
				QWidget* tab = QTabWidget::widget(i);
				QTabWidget::removeTab(i);
				delete tab;
				break;
			}
		}
	}

	void Ribbon::addGroup(const QString& tabName, const QString& groupName)
	{
		// Find Ribbon tab
		QWidget* tab = nullptr;
		for (int i = 0; i < count(); i++)
		{
			if (tabText(i).toLower() == tabName.toLower())
			{
				tab = QTabWidget::widget(i);
				break;
			}
		}

		if (tab != nullptr)
		{
			// Tab found
			// Add Ribbon group
			RibbonTab* ribbonTab = qobject_cast<RibbonTab*>(tab);
			RibbonButtonGroup* group = new RibbonButtonGroup(ribbonTab);
			ribbonTab->addGroup(group);
		}
		else
		{
			// Tab not found
			// Create tab
			addTab(tabName);

			// Add Ribbon group
			addGroup(tabName, groupName);
		}
	}

	void Ribbon::addButton(const QString& tabName, const QString& groupName, RibbonButton* button)
	{
		// Find Ribbon tab
		QWidget* tab = nullptr;
		for (int i = 0; i < count(); i++)
		{
			if (tabText(i).toLower() == tabName.toLower())
			{
				tab = QTabWidget::widget(i);
				break;
			}
		}

		if (tab != nullptr)
		{
			// Tab found
			// Add Ribbon button
			RibbonTab* ribbonTab = static_cast<RibbonTab*>(tab);
			ribbonTab->addButton(groupName, button);
		}
		else
		{
			// Tab not found.
			// Create tab
			addTab(tabName);

			// Add Ribbon button
			addButton(tabName, groupName, button);
		}
	}

	void Ribbon::removeButton(const QString& tabName, const QString& groupName, RibbonButton* button)
	{
		// Find Ribbon tab
		QWidget* tab = nullptr;
		for (int i = 0; i < count(); i++)
		{
			if (tabText(i).toLower() == tabName.toLower())
			{
				tab = QTabWidget::widget(i);
				break;
			}
		}

		if (tab != nullptr)
		{
			// Tab found
			// Remove Ribbon button
			RibbonTab* ribbonTab = static_cast<RibbonTab*>(tab);
			ribbonTab->removeButton(groupName, button);

			if (ribbonTab->groupCount() == 0)
			{
				removeTab(tabName);
			}
		}
	}*/
}