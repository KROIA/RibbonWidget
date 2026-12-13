#include "RibbonStructure/RibbonButton.h"
#include "RibbonStructure/RibbonButtonGroup.h"
#include "Utilities/DefaultIconLoader.h"
#include <QAction>
#include <QActionEvent>
#include <QKeyEvent>
#include <QStylePainter>
#include <QStyleOptionToolButton>

namespace RibbonWidget
{
	RibbonButton::RibbonButton(RibbonButtonGroup* parent)
		: QToolButton(parent)
	{
		if(parent)
			parent->addButton(this);
	}
	RibbonButton::RibbonButton(const QString& text,
		const QString& toolTip,
		const QIcon& icon,
		bool enabled,
		RibbonButtonGroup* parent)
		: QToolButton(parent)
	{
		setText(text);
		setToolTip(toolTip);
		setIcon(icon);
		setEnabled(enabled);
		if (parent)
			parent->addButton(this);
	}

	RibbonButton::RibbonButton(const QString& text,
		const QString& toolTip,
		const QString& iconPath,
		bool enabled,
		RibbonButtonGroup* parent)
		: QToolButton(parent)
	{
		setText(text);
		setToolTip(toolTip);
		setIcon(DefaultIconLoader::getIcon(iconPath));
		setEnabled(enabled);
		if (parent)
			parent->addButton(this);
	}

	RibbonButton::RibbonButton(QAction* action, RibbonButtonGroup* parent)
		: QToolButton(parent)
	{
		// setDefaultAction() only syncs text, icon, tooltip, enabled and check state,
		// so the styling applied by RibbonButtonGroup::addButton() is not affected
		setDefaultAction(action);
		updateActionToolTip();
		if (parent)
			parent->addButton(this);
	}

	RibbonButton::~RibbonButton()
	{

	}

	void RibbonButton::setLabelWrap(bool wrap)
	{
		if (m_labelWrap == wrap)
			return;
		m_labelWrap = wrap;
		updateGeometry();
		update();
	}
	bool RibbonButton::labelWrap() const
	{
		return m_labelWrap;
	}

	QString RibbonButton::displayText() const
	{
		const QChar softHyphen(0x00AD);
		const QString label = text();
		if (!m_labelWrap)
			return label;
		QString plain = label;
		plain.remove(softHyphen);
		if (label.contains(QLatin1Char('\n')))
			return plain;
		const QFontMetrics fm = fontMetrics();
		const auto width = [&fm](const QString& s) { return fm.size(Qt::TextShowMnemonic, s).width(); };
		int bestWidth = width(plain);
		// The text room of the smallest button: its base width without the frame
		if (bestWidth <= qMax(iconSize().width(), 48) - 2 * frameWidth())
			return plain;

		// The break that gives the narrowest widest line: at a space, after a hyphen,
		// or at a soft hyphen, which is then drawn as a hyphen
		QString best = plain;
		for (int i = 0; i < label.size() - 1; ++i)
		{
			const QChar c = label.at(i);
			QString first;
			if (c == QLatin1Char(' '))
				first = label.left(i);
			else if (c == QLatin1Char('-'))
				first = label.left(i + 1);
			else if (c == softHyphen)
				first = label.left(i) + QLatin1Char('-');
			else
				continue;
			QString second = label.mid(i + 1);
			first.remove(softHyphen);
			second.remove(softHyphen);
			if (first.trimmed().isEmpty() || second.trimmed().isEmpty())
				continue;
			const int w = qMax(width(first), width(second));
			if (w < bestWidth)
			{
				bestWidth = w;
				best = first + QLatin1Char('\n') + second;
			}
		}
		return best;
	}

	QSize RibbonButton::sizeHint() const
	{
		if (!m_labelWrap || toolButtonStyle() != Qt::ToolButtonTextUnderIcon)
			return QToolButton::sizeHint();

		// The widest line plus the frame and 1 px; the height has room for two lines
		ensurePolished();
		QStyleOptionToolButton opt;
		initStyleOption(&opt);
		const QFontMetrics fm = fontMetrics();
		const QSize textSize = fm.size(Qt::TextShowMnemonic, displayText())
			.expandedTo(fm.size(Qt::TextShowMnemonic, QStringLiteral("X\nX")));
		int w = qMax(opt.iconSize.width(), textSize.width()) + 2 * frameWidth() + 1;
		const int h = opt.iconSize.height() + 4 + textSize.height();
		opt.rect.setSize(QSize(w, h));
		// Room for the menu arrow
		if (popupMode() == QToolButton::MenuButtonPopup || (opt.features & QStyleOptionToolButton::HasMenu))
			w += style()->pixelMetric(QStyle::PM_MenuButtonIndicator, &opt, this);
		return QSize(w, style()->sizeFromContents(QStyle::CT_ToolButton, &opt, QSize(w, h), this).height());
	}
	QSize RibbonButton::minimumSizeHint() const
	{
		// Icon-only: no 48 x 48 minimum, so a ribbon collapsed to icons can shrink
		if (toolButtonStyle() == Qt::ToolButtonIconOnly)
			return QToolButton::minimumSizeHint();
		// A wrapping label is never elided, a one-line label is elided below 48 px
		return m_labelWrap ? sizeHint().expandedTo(QSize(48, 48)) : QSize(48, 48);
	}

	int RibbonButton::frameWidth() const
	{
		return style()->pixelMetric(QStyle::PM_DefaultFrameWidth, nullptr, this);
	}

	void RibbonButton::paintEvent(QPaintEvent* event)
	{
		if (!m_labelWrap)
		{
			QToolButton::paintEvent(event);
			return;
		}
		QStylePainter painter(this);
		QStyleOptionToolButton opt;
		initStyleOption(&opt);
		opt.text = displayText();
		painter.drawComplexControl(QStyle::CC_ToolButton, opt);
	}

	void RibbonButton::actionEvent(QActionEvent* event)
	{
		// QToolButton re-applies the action's plain tooltip on ActionChanged
		QToolButton::actionEvent(event);
		if (event->action() && event->action() == defaultAction())
		{
			updateActionToolTip();
			// A direct setDefaultAction() sends ActionAdded first and sets the plain tooltip afterwards
			if (event->type() == QEvent::ActionAdded)
				QMetaObject::invokeMethod(this, [this]() { updateActionToolTip(); }, Qt::QueuedConnection);
		}
	}

	void RibbonButton::keyPressEvent(QKeyEvent* event)
	{
		// Space already clicks a QToolButton; Enter/Return should too
		const Qt::KeyboardModifiers mods = event->modifiers();
		if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
			&& (mods == Qt::NoModifier || mods == Qt::KeypadModifier)
			&& !event->isAutoRepeat())
		{
			animateClick();
			event->accept();
			return;
		}
		QToolButton::keyPressEvent(event);
	}

	void RibbonButton::updateActionToolTip()
	{
		QAction* action = defaultAction();
		if (!action)
			return;
		QString tip = action->toolTip();
		if (!action->shortcut().isEmpty())
			tip += QStringLiteral(" (%1)").arg(action->shortcut().toString(QKeySequence::NativeText));
		setToolTip(tip);
	}


	/*void RibbonButton::setParentGroup(RibbonButtonGroup* parentGroup)
	{
		m_parentGroup = parentGroup;
	}

	RibbonButtonGroup* RibbonButton::parentGroup() const
	{
		return m_parentGroup;
	}*/
}