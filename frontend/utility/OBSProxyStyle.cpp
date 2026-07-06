#include "OBSProxyStyle.hpp"
#include "moc_OBSProxyStyle.cpp"

#include <QPainter>
#include <QStyleOptionComplex>
#include <QStyleOptionSlider>
#include <QScrollBar>

int OBSProxyStyle::styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget,
			     QStyleHintReturn *returnData) const
{
	if (hint == SH_ComboBox_AllowWheelScrolling) {
		return 0;
	}
#ifdef __APPLE__
	if (hint == SH_ComboBox_UseNativePopup) {
		return 1;
	}
#endif

	return QProxyStyle::styleHint(hint, option, widget, returnData);
}

void OBSProxyStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option,
				       QPainter *painter, const QWidget *widget) const
{
	if (control == CC_ScrollBar) {
		if (const QStyleOptionSlider *scrollBar =
			    qstyleoption_cast<const QStyleOptionSlider *>(option)) {
			// Completely custom-draw the scrollbar to prevent the
			// native Windows style from drawing its dithered groove pattern.
			// We draw ONLY the handle — the groove/track is left transparent.

			QRect sliderRect = subControlRect(CC_ScrollBar, scrollBar,
							  SC_ScrollBarSlider, widget);

			if (sliderRect.isValid() && scrollBar->minimum != scrollBar->maximum) {
				painter->save();
				painter->setRenderHint(QPainter::Antialiasing);
				painter->setPen(Qt::NoPen);

				QColor handleColor = Qt::transparent; // Hide handle by default

				if (scrollBar->state & QStyle::State_MouseOver) {
					if (scrollBar->state & QStyle::State_Sunken)
						handleColor = QColor(255, 255, 255, 115); // pressed
					else
						handleColor = QColor(255, 255, 255, 77); // hover
				} else if (scrollBar->state & QStyle::State_Sunken) {
					handleColor = QColor(255, 255, 255, 115); // pressed (e.g. keyboard scrolling)
				}

				painter->setBrush(handleColor);
				painter->drawRoundedRect(sliderRect, 3, 3);
				painter->restore();
			}
			return;
		}
	}

	QProxyStyle::drawComplexControl(control, option, painter, widget);
}

void OBSProxyStyle::drawControl(ControlElement element, const QStyleOption *option,
				QPainter *painter, const QWidget *widget) const
{
	bool isScrollBar = (widget && qobject_cast<const QScrollBar *>(widget)) ||
			   (option && option->styleObject &&
			    qobject_cast<const QScrollBar *>(option->styleObject));

	if (isScrollBar) {
		// Do not draw any standard control elements for scrollbars (tracks, arrows, buttons)
		return;
	}

	QProxyStyle::drawControl(element, option, painter, widget);
}

void OBSProxyStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option,
				  QPainter *painter, const QWidget *widget) const
{
	bool isScrollBar = (widget && qobject_cast<const QScrollBar *>(widget)) ||
			   (option && option->styleObject &&
			    qobject_cast<const QScrollBar *>(option->styleObject));

	if (isScrollBar) {
		// Do not draw any primitives (borders, backgrounds, etc) for scrollbars
		return;
	}

	QProxyStyle::drawPrimitive(element, option, painter, widget);
}
void OBSProxyStyle::polish(QWidget *widget)
{
	if (qobject_cast<QScrollBar *>(widget)) {
		widget->setAutoFillBackground(false);
		widget->setAttribute(Qt::WA_OpaquePaintEvent, false);

		QPalette pal = widget->palette();
		pal.setBrush(QPalette::Window, Qt::transparent);
		pal.setBrush(QPalette::Base, Qt::transparent);
		pal.setBrush(QPalette::Button, Qt::transparent);
		widget->setPalette(pal);
	}

	QProxyStyle::polish(widget);
}
int OBSInvisibleCursorProxyStyle::pixelMetric(PixelMetric metric, const QStyleOption *option,
					      const QWidget *widget) const
{

	if (metric == PM_TextCursorWidth) {
		return 0;
	}

	return QProxyStyle::pixelMetric(metric, option, widget);
}
