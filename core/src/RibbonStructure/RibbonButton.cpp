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
		// A wrapping button takes its minimum from minimumSizeHint(), so the label is never elided
		setMinimumSize(wrap ? QSize(0, 0) : QSize(48, 48));
		updateGeometry();
		update();
	}
	bool RibbonButton::labelWrap() const
	{
		return m_labelWrap;
	}

	QString RibbonButton::displayText() const
	{
		const QString label = text();
		if (!m_labelWrap || label.contains(QLatin1Char('\n')))
			return label;
		const QFontMetrics fm = fontMetrics();
		const auto width = [&fm](const QString& s) { return fm.size(Qt::TextShowMnemonic, s).width(); };
		int bestWidth = width(label);
		if (bestWidth <= qMax(iconSize().width(), 48))
			return label;

		// The break that gives the narrowest widest line
		QString best = label;
		for (int i = 0; i < label.size() - 1; ++i)
		{
			const QChar c = label.at(i);
			if (c != QLatin1Char(' ') && c != QLatin1Char('-'))
				continue;
			const QString first = c == QLatin1Char(' ') ? label.left(i) : label.left(i + 1);
			const QString second = label.mid(i + 1);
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

		// As QToolButton::sizeHint(), with the wrapped label and room for two lines
		ensurePolished();
		QStyleOptionToolButton opt;
		initStyleOption(&opt);
		const QFontMetrics fm = fontMetrics();
		QSize textSize = fm.size(Qt::TextShowMnemonic, displayText())
			.expandedTo(fm.size(Qt::TextShowMnemonic, QStringLiteral("X\nX")));
		textSize.rwidth() += 2 * fm.horizontalAdvance(QLatin1Char(' '));
		int w = qMax(opt.iconSize.width(), textSize.width());
		const int h = opt.iconSize.height() + 4 + textSize.height();
		opt.rect.setSize(QSize(w, h));
		if (popupMode() == QToolButton::MenuButtonPopup)
			w += style()->pixelMetric(QStyle::PM_MenuButtonIndicator, &opt, this);
		return style()->sizeFromContents(QStyle::CT_ToolButton, &opt, QSize(w, h), this);
	}
	QSize RibbonButton::minimumSizeHint() const
	{
		if (!m_labelWrap)
			return QToolButton::minimumSizeHint();
		return sizeHint().expandedTo(QSize(48, 48));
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