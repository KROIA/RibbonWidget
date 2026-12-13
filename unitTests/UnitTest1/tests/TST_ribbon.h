#pragma once

#include "UnitTest.h"
#include "RibbonWidget.h"
#include <QApplication>
#include <QToolBar>
#include <QAction>
#include <QPointer>
#include <QMenu>
#include <QStyle>
#include <vector>

using namespace RibbonWidget;

class TST_ribbon : public UnitTest::Test
{
	TEST_CLASS(TST_ribbon)
public:
	TST_ribbon()
		: Test("TST_ribbon")
	{
		ADD_TEST(TST_ribbon::tabWithoutParent);
		ADD_TEST(TST_ribbon::doubleAddTab);
		ADD_TEST(TST_ribbon::destructionOrder);
		ADD_TEST(TST_ribbon::hideShowTab);
		ADD_TEST(TST_ribbon::currentTab);
		ADD_TEST(TST_ribbon::removeTab);
		ADD_TEST(TST_ribbon::actionButton);
		ADD_TEST(TST_ribbon::paletteSwitch);
		ADD_TEST(TST_ribbon::labelWrap);
		ADD_TEST(TST_ribbon::labelWrapMetrics);
		ADD_TEST(TST_ribbon::accentColor);
		ADD_TEST(TST_ribbon::tabWithGroups);
		ADD_TEST(TST_ribbon::initialOrientation);
		ADD_TEST(TST_ribbon::removeGroupAndButton);
		ADD_TEST(TST_ribbon::buttonsByGroupName);
		ADD_TEST(TST_ribbon::buttonMetaObject);
		ADD_TEST(TST_ribbon::directDefaultAction);
	}

private:

	TEST_FUNCTION(tabWithoutParent)
	{
		TEST_START;
		RibbonTab* a = new RibbonTab();
		RibbonTab* b = new RibbonTab("t", "icon");
		TEST_ASSERT(a->parent() == nullptr);
		TEST_ASSERT(b->getTitle() == "t");

		// Added later
		QToolBar toolBar;
		Ribbon* ribbon = new Ribbon(&toolBar);
		ribbon->addTab(a);
		TEST_COMPARE(ribbon->getTabWidget()->count(), 1);
		delete b;
	}

	TEST_FUNCTION(doubleAddTab)
	{
		TEST_START;
		QToolBar toolBar;
		Ribbon* ribbon = new Ribbon(&toolBar);
		RibbonTab* tab = new RibbonTab("Tab", QIcon(), {}, ribbon);
		ribbon->addTab(tab);
		ribbon->addTab(nullptr);
		TEST_COMPARE(ribbon->getTabWidget()->count(), 1);

		tab->setTitle("Renamed");
		TEST_ASSERT(ribbon->getTabWidget()->tabText(0) == "Renamed");
	}

	TEST_FUNCTION(destructionOrder)
	{
		TEST_START;
		{
			// Toolbar first: the ribbon is a child of the toolbar
			QToolBar* toolBar = new QToolBar;
			QPointer<Ribbon> ribbon = new Ribbon(toolBar);
			new RibbonTab("Tab", QIcon(), {}, ribbon);
			QPointer<QTabWidget> tabWidget = ribbon->getTabWidget();
			delete toolBar;
			TEST_ASSERT(ribbon.isNull());
			TEST_ASSERT(tabWidget.isNull());
		}
		{
			// Ribbon first
			QToolBar* toolBar = new QToolBar;
			Ribbon* ribbon = new Ribbon(toolBar);
			new RibbonTab("Tab", QIcon(), {}, ribbon);
			QPointer<QTabWidget> tabWidget = ribbon->getTabWidget();
			delete ribbon;
			TEST_ASSERT(tabWidget.isNull());
			delete toolBar;
		}
		{
			// Tab widget deleted by someone else first
			QToolBar* toolBar = new QToolBar;
			Ribbon* ribbon = new Ribbon(toolBar);
			delete ribbon->getTabWidget();
			TEST_ASSERT(ribbon->getTabWidget() == nullptr);
			RibbonTab* tab = new RibbonTab();
			ribbon->addTab(tab);
			delete tab;
			delete ribbon;
			delete toolBar;
		}
		{
			// No toolbar
			Ribbon* ribbon = new Ribbon();
			QPointer<QTabWidget> tabWidget = ribbon->getTabWidget();
			new RibbonTab("Tab", QIcon(), {}, ribbon);
			delete ribbon;
			TEST_ASSERT(tabWidget.isNull());
		}
	}

	TEST_FUNCTION(hideShowTab)
	{
		TEST_START;
		QToolBar toolBar;
		Ribbon* ribbon = new Ribbon(&toolBar);
		RibbonTab* a = new RibbonTab("A", QIcon(), {}, ribbon);
		RibbonTab* b = new RibbonTab("B", QIcon(), {}, ribbon);
		RibbonTab* c = new RibbonTab("C", QIcon(), {}, ribbon);
		RibbonButtonGroup* group = new RibbonButtonGroup("Group", b);
		new RibbonButton("Btn", "Btn", QIcon(), true, group);
		QTabWidget* tw = ribbon->getTabWidget();

		ribbon->setTabVisible(b, false);
		TEST_ASSERT_FALSE(ribbon->isTabVisible(b));
		TEST_ASSERT(ribbon->isTabVisible(a));
		TEST_COMPARE(tw->count(), 3);
		ribbon->setTabVisible(b, true);
		TEST_ASSERT(ribbon->isTabVisible(b));
		TEST_COMPARE(tw->indexOf(b), 1);
		TEST_COMPARE(b->groupCount(), 1);
		TEST_COMPARE(group->buttonCount(), 1);
		TEST_COMPARE(tw->indexOf(c), 2);

		// Unknown / null tab
		RibbonTab* foreign = new RibbonTab();
		ribbon->setTabVisible(foreign, false);
		ribbon->setTabVisible(nullptr, false);
		TEST_ASSERT_FALSE(ribbon->isTabVisible(foreign));
		TEST_ASSERT_FALSE(ribbon->isTabVisible(nullptr));
		delete foreign;
	}

	TEST_FUNCTION(currentTab)
	{
		TEST_START;
		for (Qt::Orientation orientation : { Qt::Horizontal, Qt::Vertical })
		{
			QToolBar toolBar;
			Ribbon* ribbon = new Ribbon(&toolBar);
			RibbonTab* a = new RibbonTab("A", QIcon(), {}, ribbon);
			RibbonTab* b = new RibbonTab("B", QIcon(), {}, ribbon);
			RibbonTab* c = new RibbonTab("C", QIcon(), {}, ribbon);
			toolBar.setOrientation(orientation);
			TEST_ASSERT(ribbon->currentTab() == a);

			std::vector<RibbonTab*> emitted;
			bool stale = false;
			QObject::connect(ribbon, &Ribbon::currentTabChanged, ribbon, [&](RibbonTab* tab) {
				emitted.push_back(tab);
				if (tab && (!ribbon->isTabVisible(tab) || ribbon->currentTab() != tab))
					stale = true;
				});

			ribbon->setCurrentTab(b);
			TEST_ASSERT(ribbon->currentTab() == b);
			TEST_COMPARE(emitted.size(), size_t(1));
			TEST_ASSERT(emitted.back() == b);

			ribbon->setCurrentTab(b); // no change, no signal
			TEST_COMPARE(emitted.size(), size_t(1));

			// Hiding the current tab moves to the next visible one
			ribbon->setTabVisible(b, false);
			TEST_ASSERT(ribbon->currentTab() == c);
			TEST_ASSERT(emitted.back() == c);

			// Hidden / unknown / null tab cannot become current
			ribbon->setCurrentTab(b);
			ribbon->setCurrentTab(nullptr);
			TEST_ASSERT(ribbon->currentTab() == c);

			// Last tab hidden: previous visible one
			ribbon->setTabVisible(c, false);
			TEST_ASSERT(ribbon->currentTab() == a);

			// All hidden: no current tab
			ribbon->setTabVisible(a, false);
			TEST_ASSERT(ribbon->currentTab() == nullptr);
			TEST_ASSERT(emitted.back() == nullptr);

			ribbon->setTabVisible(b, true);
			TEST_ASSERT(ribbon->currentTab() != nullptr);
			TEST_ASSERT(emitted.back() == ribbon->currentTab());
			TEST_ASSERT_FALSE(stale);

			if (orientation == Qt::Vertical)
				TEST_ASSERT(ribbon->getTabWidget()->tabPosition() == QTabWidget::West);
		}
	}

	TEST_FUNCTION(removeTab)
	{
		TEST_START;
		QToolBar toolBar;
		Ribbon* ribbon = new Ribbon(&toolBar);
		RibbonTab* a = new RibbonTab("A", QIcon(), {}, ribbon);
		RibbonTab* b = new RibbonTab("B", QIcon(), {}, ribbon);
		QTabWidget* tw = ribbon->getTabWidget();

		ribbon->removeTab(a);
		TEST_COMPARE(tw->count(), 1);
		TEST_ASSERT(a->parent() == nullptr);
		TEST_ASSERT(ribbon->currentTab() == b);
		a->setTitle("A2"); // disconnected: must not touch the ribbon
		TEST_ASSERT(tw->tabText(0) == "B");

		ribbon->removeTab(a); // not in ribbon: no-op
		ribbon->addTab(a);
		TEST_COMPARE(tw->count(), 2);
		TEST_COMPARE(tw->indexOf(a), 1);
		a->setTitle("A3");
		TEST_ASSERT(tw->tabText(1) == "A3");
	}

	TEST_FUNCTION(actionButton)
	{
		TEST_START;
		QToolBar toolBar;
		Ribbon* ribbon = new Ribbon(&toolBar);
		RibbonTab* tab = new RibbonTab("Tab", QIcon(), {}, ribbon);
		RibbonButtonGroup* group = new RibbonButtonGroup("Group", tab);

		QAction action("Undo");
		action.setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Z));
		const QString shortcut = action.shortcut().toString(QKeySequence::NativeText);

		RibbonButton* button = new RibbonButton(&action, group);
		InformativeToolButton* infoButton = new InformativeToolButton(&action, group);

		for (RibbonButton* btn : { button, static_cast<RibbonButton*>(infoButton) })
		{
			// Ribbon styling kept
			TEST_ASSERT(btn->iconSize() == QSize(32, 32));
			TEST_ASSERT(btn->toolButtonStyle() == Qt::ToolButtonTextUnderIcon);
			TEST_ASSERT(btn->autoRaise());
			TEST_ASSERT(btn->minimumSizeHint() == QSize(48, 48));
			TEST_ASSERT(btn->text() == "Undo");
			TEST_ASSERT(btn->toolTip() == "Undo (" + shortcut + ")");
		}

		action.setEnabled(false);
		TEST_ASSERT_FALSE(button->isEnabled());
		action.setEnabled(true);
		TEST_ASSERT(button->isEnabled());

		action.setText("Undo typing");
		TEST_ASSERT(button->text() == "Undo typing");
		TEST_ASSERT(button->toolTip() == "Undo typing (" + shortcut + ")");

		action.setToolTip("Revert");
		TEST_ASSERT(button->toolTip() == "Revert (" + shortcut + ")");
		action.setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Y));
		TEST_ASSERT(button->toolTip() == "Revert (" + action.shortcut().toString(QKeySequence::NativeText) + ")");
		TEST_ASSERT(infoButton->toolTip() == button->toolTip());

		int triggered = 0;
		QObject::connect(&action, &QAction::triggered, [&triggered]() { ++triggered; });
		button->click();
		TEST_COMPARE(triggered, 1);

		action.setCheckable(true);
		TEST_ASSERT(button->isCheckable());
		action.setChecked(true);
		TEST_ASSERT(button->isChecked());
		button->click();
		TEST_COMPARE(triggered, 2);
		TEST_ASSERT_FALSE(action.isChecked());
		TEST_ASSERT_FALSE(button->isChecked());

		// Styling still intact after action changes
		TEST_ASSERT(button->iconSize() == QSize(32, 32));
		TEST_ASSERT(button->toolButtonStyle() == Qt::ToolButtonTextUnderIcon);
	}

	TEST_FUNCTION(paletteSwitch)
	{
		TEST_START;
		const QPalette original = QApplication::palette();
		QPalette light = original;
		light.setColor(QPalette::Window, QColor(240, 240, 240));
		light.setColor(QPalette::Mid, QColor(160, 160, 160));
		QPalette dark = original;
		dark.setColor(QPalette::Window, QColor(40, 40, 40));
		dark.setColor(QPalette::Mid, QColor(90, 90, 90));

		QToolBar toolBar;
		Ribbon* ribbon = new Ribbon(&toolBar);
		new RibbonTab("Tab", QIcon(), {}, ribbon);
		QTabWidget* tw = ribbon->getTabWidget();
		toolBar.show();

		for (const QPalette* pal : { &light, &dark, &light, &dark })
		{
			QApplication::setPalette(*pal);
			QCoreApplication::processEvents();
			TEST_ASSERT(tw->palette().color(QPalette::Window) == pal->color(QPalette::Window));
			TEST_ASSERT(tw->styleSheet().contains(pal->color(QPalette::Mid).name()));
		}

		// A palette the application set on the tab widget itself is kept
		QPalette own = dark;
		own.setColor(QPalette::Window, QColor(10, 80, 10));
		tw->setPalette(own);
		QApplication::setPalette(light);
		QCoreApplication::processEvents();
		TEST_ASSERT(tw->palette().color(QPalette::Window) == own.color(QPalette::Window));

		QApplication::setPalette(original);
		QCoreApplication::processEvents();
	}

	TEST_FUNCTION(labelWrap)
	{
		TEST_START;
		QToolBar toolBar;
		Ribbon* ribbon = new Ribbon(&toolBar);
		RibbonTab* tab = new RibbonTab("Tab", QIcon(), {}, ribbon);
		RibbonButtonGroup* group = new RibbonButtonGroup("Group", tab);
		RibbonButton* longBtn = new RibbonButton("Simulation starten", "Start", QIcon(), true, group);
		RibbonButton* shortBtn = new RibbonButton("OK", "OK", QIcon(), true, group);

		// Off by default: unchanged
		TEST_ASSERT_FALSE(longBtn->labelWrap());
		TEST_ASSERT(longBtn->displayText() == "Simulation starten");
		TEST_ASSERT(longBtn->minimumSizeHint() == QSize(48, 48));
		const QSize oneLine = longBtn->sizeHint();

		longBtn->setLabelWrap(true);
		shortBtn->setLabelWrap(true);
		TEST_ASSERT(longBtn->displayText() == "Simulation\nstarten");
		TEST_ASSERT(longBtn->text() == "Simulation starten");
		TEST_ASSERT(shortBtn->displayText() == "OK");
		TEST_COMPARE(longBtn->sizeHint().height(), shortBtn->sizeHint().height());
		TEST_ASSERT(longBtn->sizeHint().height() > oneLine.height());
		TEST_ASSERT(longBtn->sizeHint().width() < oneLine.width());
		TEST_ASSERT(longBtn->minimumSizeHint().width() > longBtn->fontMetrics().horizontalAdvance("Simulation"));
		TEST_ASSERT(shortBtn->minimumSizeHint().width() >= 48);

		// Break after a hyphen
		RibbonButton* hyphen = new RibbonButton("Schnell-Export", "", QIcon(), true, group);
		hyphen->setLabelWrap(true);
		TEST_ASSERT(hyphen->displayText() == "Schnell-\nExport");

		// Added to a group after setLabelWrap(): keeps the label-sized minimum
		RibbonButton* later = new RibbonButton("Simulation starten", "", QIcon(), true);
		later->setLabelWrap(true);
		group->addButton(later);
		TEST_ASSERT(later->minimumSizeHint() == longBtn->minimumSizeHint());

		// Action-bound: the action keeps one line, a new text is wrapped again
		QAction action("Simulation starten");
		action.setToolTip("Start the simulation");
		RibbonButton* actBtn = new RibbonButton(&action, group);
		actBtn->setLabelWrap(true);
		TEST_ASSERT(actBtn->displayText() == "Simulation\nstarten");
		TEST_ASSERT(action.text() == "Simulation starten");
		TEST_ASSERT_FALSE(actBtn->toolTip().contains('\n'));
		action.setText("Momentaufnahme erstellen");
		TEST_ASSERT(actBtn->displayText() == "Momentaufnahme\nerstellen");
		TEST_ASSERT(action.text() == "Momentaufnahme erstellen");

		// Painting works for both kinds of buttons
		InformativeToolButton* info = new InformativeToolButton("Simulation starten", "", QIcon(), true, group);
		info->setLabelWrap(true);
		TEST_ASSERT_FALSE(info->grab().isNull());
		TEST_ASSERT_FALSE(longBtn->grab().isNull());

		longBtn->setLabelWrap(false);
		TEST_ASSERT(longBtn->displayText() == "Simulation starten");
		TEST_ASSERT(longBtn->minimumSizeHint() == QSize(48, 48));
	}

	TEST_FUNCTION(labelWrapMetrics)
	{
		TEST_START;
		QToolBar toolBar;
		Ribbon* ribbon = new Ribbon(&toolBar);
		RibbonTab* tab = new RibbonTab("Tab", QIcon(), {}, ribbon);
		RibbonButtonGroup* group = new RibbonButtonGroup("Group", tab);
		RibbonButton* btn = new RibbonButton("Simulation starten", "", QIcon(), true, group);
		btn->setLabelWrap(true);
		const QFontMetrics fm = btn->fontMetrics();
		const int fw = btn->style()->pixelMetric(QStyle::PM_DefaultFrameWidth, nullptr, btn);

		// Width: widest line plus the frame and 1 px
		const int lines = fm.size(Qt::TextShowMnemonic, "Simulation\nstarten").width();
		TEST_COMPARE(btn->sizeHint().width(), qMax(32, lines) + 2 * fw + 1);

		// Break threshold: the text room of a 48 px button
		RibbonButton* fits = new RibbonButton("i i", "", QIcon(), true, group);
		fits->setLabelWrap(true);
		TEST_ASSERT(fits->displayText() == "i i");
		QString wide = "W W";
		while (fm.size(Qt::TextShowMnemonic, wide).width() <= 48 - 2 * fw)
			wide.prepend('W');
		RibbonButton* breaks = new RibbonButton(wide, "", QIcon(), true, group);
		breaks->setLabelWrap(true);
		TEST_ASSERT(breaks->displayText().contains('\n'));

		// Soft hyphens: a break shows '-', otherwise they are dropped
		const QString shy(QChar(0x00AD));
		RibbonButton* compound = new RibbonButton("Strom" + shy + "versorgungs" + shy + "netz", "", QIcon(), true, group);
		compound->setLabelWrap(true);
		TEST_ASSERT(compound->displayText().contains("-\n"));
		TEST_ASSERT_FALSE(compound->displayText().contains(shy));
		RibbonButton* shortShy = new RibbonButton("O" + shy + "K", "", QIcon(), true, group);
		shortShy->setLabelWrap(true);
		TEST_ASSERT(shortShy->displayText() == "OK");

		// Menu button: room for the arrow
		QMenu menu;
		menu.addAction("Item");
		RibbonButton* menuBtn = new RibbonButton("Simulation starten", "", QIcon(), true, group);
		menuBtn->setLabelWrap(true);
		menuBtn->setMenu(&menu);
		menuBtn->setPopupMode(QToolButton::InstantPopup);
		TEST_COMPARE(menuBtn->sizeHint().width(),
			btn->sizeHint().width() + menuBtn->style()->pixelMetric(QStyle::PM_MenuButtonIndicator, nullptr, menuBtn));

		// Icon-only: no 48 x 48 minimum, restored with text
		QPixmap pixmap(32, 32);
		pixmap.fill(Qt::red);
		for (RibbonButton* b : { btn, fits })
		{
			b->setIcon(QIcon(pixmap)); // without an icon, Qt sizes an icon-only button by its text
			b->setLabelWrap(b == btn);
			b->setToolButtonStyle(Qt::ToolButtonIconOnly);
			TEST_ASSERT(b->minimumSizeHint().width() < 48);
			b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
		}
		TEST_ASSERT(btn->minimumSizeHint().width() >= 48);
		TEST_ASSERT(fits->minimumSizeHint() == QSize(48, 48));
	}

	/// Colour of the tab bar pixel at a logical position
	static QColor tabBarPixel(QTabBar* bar, int x, int y)
	{
		const QImage img = bar->grab().toImage();
		const qreal dpr = img.devicePixelRatio();
		return img.pixelColor(int(x * dpr), int(y * dpr));
	}
	static QColor blended(const QColor& c, const QColor& base, int percent)
	{
		return QColor((c.red() * percent + base.red() * (100 - percent)) / 100,
			(c.green() * percent + base.green() * (100 - percent)) / 100,
			(c.blue() * percent + base.blue() * (100 - percent)) / 100);
	}

	TEST_FUNCTION(accentColor)
	{
		TEST_START;
		QToolBar toolBar;
		Ribbon* ribbon = new Ribbon(&toolBar);
		RibbonTab* a = new RibbonTab("Circuit", QIcon(), {}, ribbon);
		RibbonTab* b = new RibbonTab("Frame", QIcon(), {}, ribbon);
		RibbonTab* c = new RibbonTab("Plain", QIcon(), {}, ribbon);
		QTabBar* bar = ribbon->getTabBar();
		toolBar.show();
		QCoreApplication::processEvents();

		const QColor red(220, 40, 40);
		const QColor blue(30, 90, 220);
		std::vector<QColor> emitted;
		QObject::connect(a, &RibbonTab::accentColorChanged, [&](const QColor& col) { emitted.push_back(col); });
		TEST_ASSERT_FALSE(a->accentColor().isValid());
		a->setAccentColor(red);
		a->setAccentColor(red); // unchanged: no signal
		b->setAccentColor(blue);
		TEST_ASSERT(a->accentColor() == red);
		TEST_COMPARE(emitted.size(), size_t(1));
		TEST_COMPARE(ribbon->accentLineWidth(), 3);

		const QColor bg = ribbon->getTabWidget()->palette().color(QPalette::Window);
		const QColor text = ribbon->getTabWidget()->palette().color(QPalette::WindowText);
		const auto lineAt = [&](RibbonTab* tab, int row) {
			const QRect r = bar->tabRect(ribbon->getTabWidget()->indexOf(tab));
			return tabBarPixel(bar, r.center().x(), r.top() + 1 + row);
		};
		const auto interior = [&](RibbonTab* tab) {
			const QRect r = bar->tabRect(ribbon->getTabWidget()->indexOf(tab));
			return tabBarPixel(bar, r.left() + 4, r.center().y());
		};
		const auto check = [&]() {
			TEST_ASSERT(lineAt(a, 1) == red);
			TEST_ASSERT(lineAt(b, 1) == blue);
			TEST_ASSERT(lineAt(c, 1) != red && lineAt(c, 1) != blue);
			TEST_ASSERT(bar->tabTextColor(ribbon->getTabWidget()->indexOf(a)) == text);
			TEST_ASSERT_FALSE(bar->tabTextColor(ribbon->getTabWidget()->indexOf(c)).isValid());
		};

		ribbon->setCurrentTab(a);
		check();
		TEST_ASSERT(interior(a) == blended(red, bg, 18)); // selected: tinted
		TEST_ASSERT(interior(b) == bg);                   // not selected: plain background
		TEST_ASSERT(interior(c) == bg);

		// Line width
		TEST_ASSERT(lineAt(a, 5) != red);
		ribbon->setAccentLineWidth(6);
		TEST_ASSERT(lineAt(a, 5) == red);
		ribbon->setAccentLineWidth(3);

		// Hide / show and remove / add: the colours stay with their tabs
		ribbon->setTabVisible(a, false);
		ribbon->setTabVisible(a, true);
		ribbon->removeTab(b);
		ribbon->addTab(b);
		ribbon->setCurrentTab(a);
		QCoreApplication::processEvents();
		check();

		// Accent removed: plain again
		b->setAccentColor(QColor());
		TEST_ASSERT(lineAt(b, 1) != blue);
		TEST_ASSERT_FALSE(bar->tabTextColor(ribbon->getTabWidget()->indexOf(b)).isValid());

		// Palette switch: the tint follows the new Window colour
		const QPalette original = QApplication::palette();
		QPalette dark = original;
		dark.setColor(QPalette::Window, QColor(40, 40, 40));
		dark.setColor(QPalette::WindowText, QColor(250, 250, 250));
		QApplication::setPalette(dark);
		QCoreApplication::processEvents();
		TEST_ASSERT(interior(a) == blended(red, QColor(40, 40, 40), 18));
		TEST_ASSERT(bar->tabTextColor(ribbon->getTabWidget()->indexOf(a)) == QColor(250, 250, 250));
		QApplication::setPalette(original);
		QCoreApplication::processEvents();
	}

	TEST_FUNCTION(tabWithGroups)
	{
		TEST_START;
		QToolBar toolBar;
		Ribbon* ribbon = new Ribbon(&toolBar);
		RibbonButtonGroup* g1 = new RibbonButtonGroup("G1");
		RibbonButtonGroup* g2 = new RibbonButtonGroup("G2");
		RibbonTab* a = new RibbonTab("A", QIcon(), { g1, g2 }, ribbon);
		TEST_COMPARE(a->groupCount(), 2);
		TEST_ASSERT(g1->parentWidget() != nullptr && a->isAncestorOf(g1));

		RibbonButtonGroup* g3 = new RibbonButtonGroup("G3");
		RibbonTab* b = new RibbonTab("B", ":/icons/add.png", { g3 }, ribbon);
		TEST_COMPARE(b->groupCount(), 1);
		TEST_ASSERT(b->isAncestorOf(g3));
	}

	/// Row and column of a group in its tab's grid
	static std::pair<int, int> gridCell(RibbonButtonGroup* group)
	{
		QGridLayout* grid = qobject_cast<QGridLayout*>(group->parentWidget()->layout());
		int row = -1, col = -1, rowSpan = 0, colSpan = 0;
		if (grid)
			grid->getItemPosition(grid->indexOf(group), &row, &col, &rowSpan, &colSpan);
		return { row, col };
	}

	TEST_FUNCTION(initialOrientation)
	{
		TEST_START;
		{
			// Toolbar vertical before the ribbon exists
			QToolBar toolBar;
			toolBar.setOrientation(Qt::Vertical);
			Ribbon* ribbon = new Ribbon(&toolBar);
			TEST_ASSERT(ribbon->getTabWidget()->tabPosition() == QTabWidget::West);
			RibbonTab* tab = new RibbonTab("A", QIcon(), {}, ribbon);
			new RibbonButtonGroup("G1", tab);
			RibbonButtonGroup* g2 = new RibbonButtonGroup("G2", tab);
			TEST_ASSERT(gridCell(g2) == std::make_pair(1, 0)); // stacked
		}
		{
			// Tab added after a flip, and re-added after flipping back
			QToolBar toolBar;
			Ribbon* ribbon = new Ribbon(&toolBar);
			toolBar.setOrientation(Qt::Vertical);
			RibbonTab* tab = new RibbonTab("B", QIcon(), {}, ribbon);
			new RibbonButtonGroup("G1", tab);
			RibbonButtonGroup* g2 = new RibbonButtonGroup("G2", tab);
			TEST_ASSERT(gridCell(g2) == std::make_pair(1, 0));

			ribbon->removeTab(tab);
			toolBar.setOrientation(Qt::Horizontal);
			ribbon->addTab(tab);
			TEST_ASSERT(gridCell(g2) == std::make_pair(0, 1)); // side by side
		}
	}

	TEST_FUNCTION(removeGroupAndButton)
	{
		TEST_START;
		QToolBar toolBar;
		Ribbon* ribbon = new Ribbon(&toolBar);
		RibbonTab* tab = new RibbonTab("A", QIcon(), {}, ribbon);
		RibbonButtonGroup* g1 = new RibbonButtonGroup("G1", tab);
		RibbonButtonGroup* g2 = new RibbonButtonGroup("G2", tab);
		RibbonButtonGroup* g3 = new RibbonButtonGroup("G3", tab);

		// Group: detached, caller owns it; the others close the gap
		tab->removeGroup(g2);
		TEST_COMPARE(tab->groupCount(), 2);
		TEST_ASSERT(g2->parent() == nullptr);
		TEST_ASSERT(gridCell(g1) == std::make_pair(0, 0));
		TEST_ASSERT(gridCell(g3) == std::make_pair(0, 1));
		tab->removeGroup(g2);      // not in the tab: no-op
		tab->removeGroup(nullptr);
		TEST_COMPARE(tab->groupCount(), 2);

		// Added again: its own cell, no overlap
		tab->addGroup(g2);
		TEST_COMPARE(tab->groupCount(), 3);
		TEST_ASSERT(gridCell(g2) == std::make_pair(0, 2));

		// Button: detached, caller owns it
		RibbonButton* b1 = new RibbonButton("B1", "", QIcon(), true, g1);
		RibbonButton* b2 = new RibbonButton("B2", "", QIcon(), true, g1);
		g1->removeButton(b1);
		TEST_COMPARE(g1->buttonCount(), 1);
		TEST_ASSERT(b1->parent() == nullptr);
		g3->removeButton(b2);      // not in that group: no-op
		g1->removeButton(nullptr);
		TEST_COMPARE(g1->buttonCount(), 1);
		TEST_ASSERT(b2->parent() == g1);
		g1->addButton(b1);
		TEST_COMPARE(g1->buttonCount(), 2);

		// By name: an emptied group is deleted
		QPointer<RibbonButtonGroup> watch = g3;
		RibbonButton* b3 = new RibbonButton("B3", "", QIcon(), true, g3);
		tab->removeButton("G3", b3);
		TEST_ASSERT(b3->parent() == nullptr);
		TEST_ASSERT(watch.isNull());
		TEST_COMPARE(tab->groupCount(), 2);
		delete b3;
	}

	TEST_FUNCTION(buttonsByGroupName)
	{
		TEST_START;
		QToolBar toolBar;
		Ribbon* ribbon = new Ribbon(&toolBar);
		RibbonTab* tab = new RibbonTab("A", QIcon(), {}, ribbon);

		// No groups yet: a new group named "New", added once
		RibbonButton* b1 = new RibbonButton("B1", "", QIcon(), true);
		tab->addButton("New", b1);
		TEST_COMPARE(tab->groupCount(), 1);
		RibbonButtonGroup* g = qobject_cast<RibbonButtonGroup*>(b1->parent());
		TEST_ASSERT(g != nullptr);
		TEST_ASSERT(g->getTitle() == "New");

		// Same name (case ignored): same group
		RibbonButton* b2 = new RibbonButton("B2", "", QIcon(), true);
		tab->addButton("new", b2);
		TEST_COMPARE(tab->groupCount(), 1);
		TEST_COMPARE(g->buttonCount(), 2);

		// Unknown name: no-op, no crash
		RibbonButton* b3 = new RibbonButton("B3", "", QIcon(), true);
		tab->removeButton("Missing", b3);
		TEST_COMPARE(g->buttonCount(), 2);
		delete b3;

		tab->removeButton("New", b1);
		TEST_COMPARE(g->buttonCount(), 1);
		delete b1;
	}

	TEST_FUNCTION(buttonMetaObject)
	{
		TEST_START;
		RibbonButton button;
		QObject* obj = &button;
		TEST_ASSERT(qobject_cast<RibbonButton*>(obj) == &button);
		TEST_ASSERT(QString(button.metaObject()->className()) == "RibbonWidget::RibbonButton");
		InformativeToolButton info;
		obj = &info;
		TEST_ASSERT(qobject_cast<RibbonButton*>(obj) == &info);

		// nullptr is not ambiguous with the QAction constructors (RW-9)
		RibbonButton nullButton(nullptr);
		InformativeToolButton nullInfo(nullptr);
		TEST_ASSERT(nullButton.parent() == nullptr && nullInfo.parent() == nullptr);
	}

	TEST_FUNCTION(directDefaultAction)
	{
		TEST_START;
		QAction action("Undo");
		action.setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Z));
		RibbonButton button;
		button.setDefaultAction(&action);
		QApplication::processEvents();
		TEST_ASSERT(button.toolTip() == "Undo (" + action.shortcut().toString(QKeySequence::NativeText) + ")");
	}
};
