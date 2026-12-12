#pragma once

#include <QToolButton>
#include <QPainter>
#include <QTimer>
#include <QLabel>

#include "RibbonWidget_base.h"
#include "RibbonStructure/RibbonButton.h"
#include "Utilities/ProgressBar.h"
#include "Utilities/LoadingCircle.h"

namespace RibbonWidget
{
    class RIBBON_WIDGET_API InformativeToolButton : public RibbonButton
    {
        Q_OBJECT
    public:
        InformativeToolButton(RibbonButtonGroup* parent = nullptr);
        InformativeToolButton(const QString& text,
            const QString& toolTip,
            const QIcon& icon,
            bool enabled,
            RibbonButtonGroup* parent = nullptr);
        InformativeToolButton(const QString& text,
            const QString& toolTip,
            const QString& iconName,
            bool enabled,
            RibbonButtonGroup* parent = nullptr);
        /// Create a button bound to an action. See RibbonButton::RibbonButton(QAction*, RibbonButtonGroup*).
        ///
        /// \param[in] action The action, not owned by the button
        /// \param[in] parent The group the button is added to
        explicit InformativeToolButton(QAction* action, RibbonButtonGroup* parent = nullptr);
        /// Same as InformativeToolButton(): keeps InformativeToolButton(nullptr) unambiguous.
        explicit InformativeToolButton(std::nullptr_t) : InformativeToolButton(static_cast<RibbonButtonGroup*>(nullptr)) {}
        ~InformativeToolButton();

        void setOverlayColor(const QColor& color);
        void setOverlayEnable(bool enable);
        void overlayFlash(float flashSpeed, int flashCount = 1, bool endWithEnabledOverlay = false);

        const QColor& getOverlayColor() const;
        bool overlayEnabled() const;

        void setProgressColor(const QColor& color);
        const QColor& getProgressColor() const;
        /// \param[in] fraction Progress from 0.0 (empty) to 1.0 (full); values outside are clamped, so 50 means full.
        void setProgress(float fraction);
        float getProgress() const;
        void setProgressBarVerticalOffset(int offset);

        void setLoadingCircleColor(const QColor& color);
        const QColor& getLoadingCircleColor() const;
        void enableLoadingCircle(bool enable);
        bool isLoadingCircleEnabled() const;
        void setLoadingCircleSpeed(float speed);
        float getLoadingCircleSpeed() const;
        void setLoadingCircleAngle(float angle);
        float getLoadingCircleAngle() const;

    private slots:
        void onUpdateTimer();
        void activateTimer();
        void stopTimer();
        void checkForTimerNeeded();

    private:
        void setup();
        void paintEvent(QPaintEvent* e) override;


        // Overlay
        QColor m_overlayColor;
        bool m_overlayEnable;
        int m_flashCount;
        bool m_doFlash;
        bool m_flashEndWithEnabledOverlay;
        float m_flashSpeed;
        float m_flashPhase;
        float m_flashEndPhase;
        float m_flashColorFactor;
        int m_progressBarVerticalOffset;


        // Loadingbar
        ProgressBar m_progressBar;

        LoadingCircle m_loadingCircle;

        QTimer* m_updateTimer;
    };

}