// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/ui/widgets/iWidgetGroupBox.h>

#include <igor/ui/iWidgetManager.h>
#include <igor/ui/theme/iWidgetTheme.h>
#include <igor/ui/user_controls/iUserControl.h>

#include <iaux/system/iaConsole.h>

#include <algorithm>
#include <cmath>
using namespace iaux;

namespace igor
{

	iWidgetGroupBox::iWidgetGroupBox(const iWidgetPtr parent)
		: iWidget(iWidgetType::iWidgetGroupBox, iWidgetKind::Widget, parent)
	{
		_configuredMinWidth = 60;
		_configuredMinHeight = 20;
	}

	void iWidgetGroupBox::setBorder(int32 border)
	{
		_border = border;
	}

	int32 iWidgetGroupBox::getBorder()
	{
		return _border;
	}

	void iWidgetGroupBox::setHeaderOnly(bool headerOnly)
	{
		_headerOnly = headerOnly;
	}

	bool iWidgetGroupBox::isHeaderOnly() const
	{
		return _headerOnly;
	}

	void iWidgetGroupBox::calcMinSize()
	{
		if (_collapsible)
		{
			con_assert(iWidgetManager::getInstance().getTheme() != nullptr, "no theme");
			const auto theme = iWidgetManager::getInstance().getTheme();
			const float32 fontSize = theme->getFontSize();
			const float32 scale = getScale();
			const int32 padding = static_cast<int32>(4 * scale);

			int32 minWidth = static_cast<int32>(theme->getFont()->measureWidth(_text, fontSize) + fontSize * 3.0f);
			int32 headerHeight = static_cast<int32>(std::ceil(fontSize * 1.5f));

			if (_headerWidget != nullptr)
			{
				minWidth += _headerWidget->getMinWidth() + padding;
				headerHeight = std::max(headerHeight, _headerWidget->getMinHeight());
			}

			int32 contentWidth = 0;
			int32 contentHeight = 0;
			if (isGrowingByContent())
			{
				for (const auto child : _children)
				{
					if (child == _headerWidget)
					{
						continue;
					}

					if (_collapsed)
					{
						std::vector<iWidgetPtr> hiddenAncestors;
						for (iWidgetPtr widget = child; widget != nullptr; widget = widget->_parent)
						{
							if (!widget->_visible)
							{
								hiddenAncestors.push_back(widget);
								widget->_visible = true;
							}
						}
						calcContentSize(child);
						for (const auto widget : hiddenAncestors)
						{
							widget->_visible = false;
						}
					}

					contentWidth = std::max(contentWidth, child->getMinWidth());
					if (!_collapsed)
					{
						contentHeight = std::max(contentHeight, child->getMinHeight());
					}
				}
			}

			_headerHeight = headerHeight + padding;
			const int32 side = _headerOnly ? 0 : _border;
			const int32 bottom = (_headerOnly || _collapsed) ? 0 : _border;
			minWidth = std::max(contentWidth, minWidth - side * 2);
			setClientArea(side, side, _headerHeight, bottom);
			updateMinSize(minWidth, contentHeight);
			return;
		}

		con_assert(iWidgetManager::getInstance().getTheme() != nullptr, "no theme");

		int32 minWidth = 0;
		int32 minHeight = 0;

		if (isGrowingByContent() &&
			!_children.empty())
		{
			iWidgetPtr widget = _children.front();
			minHeight = std::max(minHeight, widget->getMinHeight());
			minWidth = std::max(minWidth, widget->getMinWidth());

			if (!_text.isEmpty())
			{
				const float32 fontSize = iWidgetManager::getInstance().getTheme()->getFontSize();
				iTextureFontPtr font = iWidgetManager::getInstance().getTheme()->getFont();
				minWidth = std::max(minWidth, static_cast<int32>(font->measureWidth(_text, fontSize) + _border * 2.0f + fontSize * 2.0f));

				if (_headerOnly)
				{
					setClientArea(0, 0, static_cast<int32>(static_cast<float32>(_border) + fontSize * 0.75f), 0);
				}
				else
				{
					setClientArea(_border, _border, static_cast<int32>(static_cast<float32>(_border) + fontSize * 0.75), _border);
				}
			}
			else
			{
				if (_headerOnly)
				{
					setClientArea(0, 0, _border, 0);
				}
				else
				{
					setClientArea(_border, _border, _border, _border);
				}
			}
		}
		else
		{
			// TODO copy paste code
			if (_headerOnly)
			{
				setClientArea(0, 0, _border, 0);
			}
			else
			{
				setClientArea(_border, _border, _border, _border);
			}
		}

		updateMinSize(minWidth, minHeight);
	}

	void iWidgetGroupBox::setCollapsible(bool collapsible)
	{
		if (_collapsible == collapsible)
		{
			return;
		}

		if (!collapsible)
		{
			setCollapsed(false);
		}

		_collapsible = collapsible;
		_headerPressed = false;
	}

	bool iWidgetGroupBox::isCollapsible() const
	{
		return _collapsible;
	}

	void iWidgetGroupBox::releaseFocus(iWidgetPtr widget)
	{
		if (widget->hasKeyboardFocus())
		{
			widget->resetKeyboardFocus();
		}

		for (const auto child : widget->_children)
		{
			releaseFocus(child);
		}
	}

	void iWidgetGroupBox::hideContent(iWidgetPtr child)
	{
		HiddenChild hidden;
		hidden._widget = child;
		hidden._hidden = child->_visible;
		hidden._enabled = child->_enabled;
		_hiddenChildren.push_back(hidden);
		releaseFocus(child);
		child->setVisible(false);
		child->setEnabled(false);
	}

	void iWidgetGroupBox::setCollapsed(bool collapsed)
	{
		if (!_collapsible ||
			_collapsed == collapsed)
		{
			return;
		}

		_collapsed = collapsed;

		if (_collapsed)
		{
			for (const auto child : _children)
			{
				if (child != _headerWidget)
				{
					hideContent(child);
				}
			}
		}
		else
		{
			for (const auto &hidden : _hiddenChildren)
			{
				if (hidden._hidden)
				{
					hidden._widget->setVisible(true);
				}
				hidden._widget->setEnabled(hidden._enabled);
			}
			_hiddenChildren.clear();
		}

		_change(this);
	}

	bool iWidgetGroupBox::isCollapsed() const
	{
		return _collapsed;
	}

	void iWidgetGroupBox::setHeaderWidget(iWidgetPtr widget)
	{
		if (_headerWidget == widget)
		{
			return;
		}

		if (_headerWidget != nullptr)
		{
			iWidgetPtr previous = _headerWidget;
			_headerWidget = nullptr;
			removeWidget(previous);
			iWidgetManager::getInstance().deleteWidget(previous);
		}

		if (widget != nullptr)
		{
			if (widget->hasParent())
			{
				widget->getParent()->removeWidget(widget);
			}
			_headerWidget = widget;
			iWidget::addWidget(widget);
		}
	}

	iWidgetPtr iWidgetGroupBox::getHeaderWidget() const
	{
		return _headerWidget;
	}

	int32 iWidgetGroupBox::getHeaderHeight() const
	{
		return _headerHeight;
	}

	void iWidgetGroupBox::addWidget(iWidgetPtr widget)
	{
		if (widget != nullptr &&
			std::find(_children.begin(), _children.end(), widget) != _children.end())
		{
			iWidget::addWidget(widget);
			return;
		}

		iWidget::addWidget(widget);

		if (widget == nullptr)
		{
			return;
		}

		if (_headerWidget != nullptr &&
			_headerWidget != widget)
		{
			auto iter = std::find(_children.begin(), _children.end(), _headerWidget);
			if (iter != _children.end())
			{
				_children.erase(iter);
				_children.push_back(_headerWidget);
			}
		}

		if (_collapsed &&
			widget != _headerWidget)
		{
			hideContent(widget);
		}
	}

	void iWidgetGroupBox::removeWidget(iWidgetPtr widget)
	{
		for (const auto &hidden : _hiddenChildren)
		{
			if (hidden._widget == widget)
			{
				if (hidden._hidden)
				{
					widget->setVisible(true);
				}
				widget->setEnabled(hidden._enabled);
				break;
			}
		}

		iWidget::removeWidget(widget);

		if (widget == _headerWidget)
		{
			_headerWidget = nullptr;
		}

		_hiddenChildren.erase(std::remove_if(_hiddenChildren.begin(), _hiddenChildren.end(),
			[widget](const HiddenChild &hidden)
			{
				return hidden._widget == widget;
			}), _hiddenChildren.end());
	}

	void iWidgetGroupBox::clear()
	{
		iWidget::clear();
		_headerWidget = nullptr;
		_hiddenChildren.clear();
	}

	void iWidgetGroupBox::calcContentSize(iWidgetPtr widget)
	{
		for (const auto child : widget->_children)
		{
			calcContentSize(child);
		}
		widget->calcMinSize();
	}

	void iWidgetGroupBox::calcChildOffsets(std::vector<iaRectanglef> &offsets)
	{
		iWidget::calcChildOffsets(offsets);
		if (!_collapsible)
		{
			return;
		}

		for (size_t i = 0; i < _children.size(); ++i)
		{
			if (_children[i] == _headerWidget)
			{
				const int32 padding = static_cast<int32>(2 * getScale());
				const int32 width = _headerWidget->getMinWidth();
				const int32 height = _headerWidget->getMinHeight();
				offsets[i] = iaRectanglef(_actualWidth - width - padding, std::max(0, (_headerHeight - padding * 2 - height) / 2), width, height);
			}
		}
	}

	bool iWidgetGroupBox::isOnHeader(const iaVector2f &position) const
	{
		return position._x >= getActualPosX() &&
			position._x < getActualPosX() + getActualWidth() &&
			position._y >= getActualPosY() &&
			position._y < getActualPosY() + _headerHeight;
	}

	bool iWidgetGroupBox::onMouseKeyDown(const iEventMouseKeyDown &event)
	{
		if (!_collapsible)
		{
			return iWidget::onMouseKeyDown(event);
		}

		if (!isEnabled() ||
			!isMouseOver())
		{
			return false;
		}

		_headerPressed = false;
		const std::vector<iWidgetPtr> children = _children;
		bool result = false;
		for (const auto child : children)
		{
			if (child->isVisible() &&
				child->onMouseKeyDown(event))
			{
				result = true;
			}
		}

		if (result)
		{
			return true;
		}

		if (isOnHeader(event.getPosition()) &&
			event.getKey() == iKeyCode::MouseLeft)
		{
			_headerPressed = true;
			return true;
		}

		return false;
	}

	bool iWidgetGroupBox::onMouseKeyUp(const iEventMouseKeyUp &event)
	{
		if (!_collapsible)
		{
			return iWidget::onMouseKeyUp(event);
		}

		if (!isEnabled())
		{
			_headerPressed = false;
			return false;
		}

		if (_headerPressed &&
			event.getKey() == iKeyCode::MouseLeft)
		{
			_headerPressed = false;
			if (isOnHeader(event.getPosition()))
			{
				setCollapsed(!_collapsed);
				return true;
			}
			return false;
		}

		const std::vector<iWidgetPtr> children = _children;
		bool result = false;
		for (const auto child : children)
		{
			if (child->isVisible() &&
				isMouseOver() &&
				child->onMouseKeyUp(event))
			{
				result = true;
			}
		}
		return result;
	}

	void iWidgetGroupBox::setText(const iaString &text)
	{
		_text = text;
	}

	const iaString &iWidgetGroupBox::getText() const
	{
		return _text;
	}

	void iWidgetGroupBox::draw()
	{
		if (!isVisible())
		{
			return;
		}

		iWidgetManager::getInstance().getTheme()->draw(this);

		for (const auto child : _children)
		{
			if (!_collapsible ||
				child->isVisible())
			{
				child->draw();
			}
		}
	}

} // namespace igor