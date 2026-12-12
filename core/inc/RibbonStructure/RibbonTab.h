#pragma once

#include "RibbonWidget_base.h"
#include <QWidget>
#include <QIcon>
#include <QColor>
#include <QGridLayout>


namespace Ui {
class RibbonTab;
}
namespace RibbonWidget
{
	class RibbonButtonGroup;
	class RibbonButton;
	class Ribbon;
	/// A tab of the ribbon.
	///
	/// Constructing a tab with a Ribbon* parent adds it to that ribbon.
	/// Calling Ribbon::addTab() for it again is a no-op.
	/// A tab constructed without a parent can be added later with Ribbon::addTab().
	class RIBBON_WIDGET_API RibbonTab : public QWidget
	{
		Q_OBJECT
	public:
		explicit RibbonTab(Ribbon* parent = nullptr);
		explicit RibbonTab(
			const QString& tabTitle,
			const QIcon& tabIcon,
			const std::vector<RibbonButtonGroup*>& groups,
			Ribbon* parent = nullptr);
		explicit RibbonTab(
			const QString& tabTitle,
			const QString& iconPath,
			const std::vector<RibbonButtonGroup*>& groups,
			Ribbon* parent = nullptr);

		explicit RibbonTab(
			const QString& tabTitle,
			const QString& iconPath,
			Ribbon* parent = nullptr);

		virtual ~RibbonTab();



		/// Set the title of the tab.
		void setTitle(const QString& title);

		/// Get the title of the tab.
		QString getTitle() const;

		/// Set the icon of the tab.
		void setIcon(const QIcon& icon);

		/// Get the icon of the tab.
		QIcon getIcon() const;

		/// Give the tab an accent colour, like Office's contextual tabs:
		/// a coloured line on top of the tab (see Ribbon::setAccentLineWidth()), the selected tab
		/// tinted with the colour, a tinted hover and the tab text in the palette's WindowText.
		/// The colour stays with the tab when it moves, is hidden or is removed and added again.
		///
		/// \param[in] color The accent colour; an invalid QColor() removes the accent
		void setAccentColor(const QColor& color);

		/// \return The accent colour, invalid if the tab has none
		QColor accentColor() const;

		/// Add a group to the tab content.
		///
		/// \param[in] group
		void addGroup(RibbonButtonGroup* group);

		/// Remove a group from the tab content without deleting it.
		/// The group loses its parent, so the caller owns it afterwards; it can be added again with addGroup().
		/// Does nothing if the group is not in this tab.
		///
		/// \param[in] group
		void removeGroup(RibbonButtonGroup* group);

		/// Get the number of button groups in this tab content.
		///
		/// \return The number of button groups
		int groupCount() const;

		/// Add a button to the specified group.
		/// The group is created if it does not exist.
		///
		/// \param[in] groupName Name of the group
		/// \param[in] button The button
		void addButton(const QString& groupName, RibbonButton* button);

		/// Remove a button from the specified group, without deleting the button (the caller owns it afterwards).
		/// The group is deleted if it becomes empty.
		///
		/// \param[in] groupName Name of the group
		/// \param[in] button The button
		void removeButton(const QString& groupName, RibbonButton* button);

	signals: 
		void titleChanged(const QString& title);
		void iconChanged(const QIcon& icon);
		void accentColorChanged(const QColor& color);

	public slots:
		void onOrientationChanged(Qt::Orientation o);
	private:
		/// Put the groups into consecutive cells for m_orientation, followed by the spacer.
		void relayout();
		/// The group with this title (case ignored), or nullptr.
		RibbonButtonGroup* findGroup(const QString& groupName) const;

		Ui::RibbonTab* ui;
		QString m_title; ///< Name of the tab
		QIcon m_icon; ///< Icon of the tab
		QColor m_accentColor; ///< Accent colour, invalid = none
		QGridLayout* m_layout;
		Qt::Orientation m_orientation;
		QSpacerItem* m_spacer;
	};
}
