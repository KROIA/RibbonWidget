#pragma once

#include "RibbonWidget_base.h"
#include <QToolButton>
#include <QString>
#include <QIcon>
#include <cstddef>

class QAction;
class QActionEvent;
class QKeyEvent;
class QPaintEvent;

namespace RibbonWidget
{
	class RibbonButtonGroup;
	class RIBBON_WIDGET_API RibbonButton : public QToolButton
	{
		Q_OBJECT
	public:
		explicit RibbonButton(RibbonButtonGroup* parent = nullptr);
		RibbonButton(const QString& text,
			const QString& toolTip,
			const QIcon& icon,
			bool enabled,
			RibbonButtonGroup* parent = nullptr);
		RibbonButton(const QString& text,
			const QString& toolTip,
			const QString& iconPaht,
			bool enabled,
			RibbonButtonGroup* parent = nullptr);

		/// Create a button bound to an action (via QToolButton::setDefaultAction()).
		/// The button follows the action's text, tooltip, icon, enabled, checkable and checked state,
		/// and a click triggers the action.
		/// The tooltip also shows the action's shortcut, e.g. "Undo (Ctrl+Z)".
		/// The ribbon styling set by RibbonButtonGroup::addButton() is kept.
		///
		/// \param[in] action The action, not owned by the button
		/// \param[in] parent The group the button is added to
		explicit RibbonButton(QAction* action, RibbonButtonGroup* parent = nullptr);

		/// Same as RibbonButton(): keeps RibbonButton(nullptr) unambiguous next to the QAction constructor.
		explicit RibbonButton(std::nullptr_t) : RibbonButton(static_cast<RibbonButtonGroup*>(nullptr)) {}

		virtual ~RibbonButton();

		/// Show a long label on two lines instead of eliding it, like Office.
		/// A label wider than the text room of the button's base width (the icon, at least 48 px,
		/// minus twice the style's PM_DefaultFrameWidth) breaks into two balanced lines at a space,
		/// after a hyphen or at a soft hyphen (U+00AD). A soft hyphen is drawn as '-' at the end of
		/// the first line and dropped everywhere else. Only the drawn label is wrapped:
		/// text(), the action's text and the tooltip keep one line, and a new text is wrapped again.
		/// A wrapping button reserves the height of a two-line label, so one-line and two-line
		/// buttons have the same height. Its width is its widest line plus twice the frame width
		/// plus 1 px (at least 48 px), plus the menu indicator when the button has a menu.
		/// Off by default.
		///
		/// Independent of this setting, a button in Qt::ToolButtonIconOnly style has no 48 x 48
		/// minimum, so a ribbon collapsed to icons can shrink.
		///
		/// \param[in] wrap true to wrap long labels
		void setLabelWrap(bool wrap);

		/// \return true if long labels are shown on two lines
		bool labelWrap() const;

		/// The label as it is drawn: text(), with a line break when it is wrapped.
		///
		/// \return The drawn label
		QString displayText() const;

		QSize sizeHint() const override;
		/// 48 x 48 for a button with text, the label's size when it wraps,
		/// QToolButton's minimum for an icon-only button.
		QSize minimumSizeHint() const override;

		//void setParentGroup(RibbonButtonGroup* parentGroup);
		//RibbonButtonGroup* parentGroup() const;


	protected:
		/// Draws displayText() when the label wraps.
		void paintEvent(QPaintEvent* event) override;

		/// Keeps the shortcut in the tooltip when the default action changes.
		void actionEvent(QActionEvent* event) override;

		/// Enter / Return click the focused button, like Space does.
		void keyPressEvent(QKeyEvent* event) override;

	private:
		/// Set the tooltip to the default action's tooltip plus its shortcut.
		void updateActionToolTip();

		/// \return The style's PM_DefaultFrameWidth for this button
		int frameWidth() const;

		bool m_labelWrap = false;

		//RibbonButtonGroup* m_parentGroup = nullptr;
	};

	
}
