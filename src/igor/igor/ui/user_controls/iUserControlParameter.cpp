// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/ui/user_controls/iUserControlParameter.h>

#include <igor/ui/layouts/iWidgetBoxLayout.h>
#include <igor/ui/widgets/iWidgetLabel.h>
#include <igor/ui/widgets/iWidgetCheckBox.h>
#include <igor/ui/user_controls/iUserControlVector.h>

namespace igor
{

    iUserControlParameter::iUserControlParameter(const iAnyType &type, const iWidgetPtr parent)
        : iUserControl(iWidgetType::iUserControlParameter, parent), _type(type)
    {
        auto layout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, this);

        _nameTextEdit = new iWidgetLineTextEdit(layout);
        _nameTextEdit->setMinWidth(100);
        _nameTextEdit->getChangeEvent().add(iChangeDelegate(this, &iUserControlParameter::onKeyChanged));

        auto typeLabel = new iWidgetLabel(layout);
        typeLabel->setText(iAny::toString(_type));
        typeLabel->setHorizontalAlignment(iHorizontalAlignment::Left);
        typeLabel->setMinWidth(100);

        switch (_type)
        {
            case iAnyType::Bool:
            {
                _valueWidget = new iWidgetCheckBox(layout);                
                break;
            }

            case iAnyType::int64:
            {
                _valueWidget = new iWidgetLineTextEdit(layout);
                break;
            }

            case iAnyType::float64:
            {
                _valueWidget = new iWidgetLineTextEdit(layout);
                break;
            }

            case iAnyType::iaString:
            {
                _valueWidget = new iWidgetLineTextEdit(layout);
                break;
            }

            case iAnyType::iaVector2d:
            {
                _valueWidget = new iUserControlVector(2, layout);
                break;
            }

            case iAnyType::iaVector3d:
            {
                _valueWidget = new iUserControlVector(3, layout);
                break;
            }

            case iAnyType::iaVector4d:
            {
                _valueWidget = new iUserControlVector(4, layout);
                break;
            }

            default:
                con_err("unsupported type " << _type);
        }        

        _valueWidget->getChangeEvent().add(iChangeDelegate(this, &iUserControlParameter::onValueChanged));
    }

    void iUserControlParameter::onKeyChanged(iWidgetPtr source)
    {
        _change(this);
    }

    void iUserControlParameter::onValueChanged(iWidgetPtr source)
    {
        _change(this);
    }

    const iAny iUserControlParameter::getValue() const
    {
        switch(_type)
        {
            case iAnyType::Bool:
            {
                auto widget = dynamic_cast<iWidgetCheckBoxPtr>(_valueWidget);
                return widget->isChecked();
            }

            case iAnyType::int64:
            {
                auto widget = dynamic_cast<iWidgetLineTextEditPtr>(_valueWidget);
                return  iaString::toInt(widget->getText());
            }

            case iAnyType::float64:
            {
                auto widget = dynamic_cast<iWidgetLineTextEditPtr>(_valueWidget);
                return  iaString::toFloat(widget->getText());
            }

            case iAnyType::iaString:
            {
                auto widget = dynamic_cast<iWidgetLineTextEditPtr>(_valueWidget);
                return  widget->getText();
            }

            case iAnyType::iaVector2d:
            {
                auto widget = dynamic_cast<iUserControlVectorPtr>(_valueWidget);
                return iaVector2d(widget->getValue(0), widget->getValue(1));
            }

            case iAnyType::iaVector3d:
            {
                auto widget = dynamic_cast<iUserControlVectorPtr>(_valueWidget);
                return iaVector3d(widget->getValue(0), widget->getValue(1), widget->getValue(2));
            }

            case iAnyType::iaVector4d:
            {
                auto widget = dynamic_cast<iUserControlVectorPtr>(_valueWidget);
                return iaVector4d(widget->getValue(0), widget->getValue(1), widget->getValue(2), widget->getValue(3));
            }

            default:
                con_err("invalid type " << _valueWidget->getWidgetType());
        }

        return iAny();
    }

    void iUserControlParameter::setValue(const iAny &value)
    {
        switch(_type)
        {
            case iAnyType::Bool:
            {
                auto widget = dynamic_cast<iWidgetCheckBoxPtr>(_valueWidget);
                widget->setChecked(value.getValue<bool>());
                break;
            }

            case iAnyType::int64:
            {
                auto widget = dynamic_cast<iWidgetLineTextEditPtr>(_valueWidget);
                widget->setText(iaString::toString(value.getValue<int64>()));
                break;
            }

            case iAnyType::float64:
            {
                auto widget = dynamic_cast<iWidgetLineTextEditPtr>(_valueWidget);
                widget->setText(iaString::toString(value.getValue<float64>()));
                break;
            }

            case iAnyType::iaString:
            {
                auto widget = dynamic_cast<iWidgetLineTextEditPtr>(_valueWidget);
                widget->setText(value.getValue<iaString>());
                break;
            }

            case iAnyType::iaVector2d:
            {
                auto widget = dynamic_cast<iUserControlVectorPtr>(_valueWidget);
                const auto &vec = value.getValue<iaVector2d>();
                widget->setValue(0, vec._x);
                widget->setValue(1, vec._y);
                break;
            }

            case iAnyType::iaVector3d:
            {
                auto widget = dynamic_cast<iUserControlVectorPtr>(_valueWidget);
                const auto &vec = value.getValue<iaVector3d>();
                widget->setValue(0, vec._x);
                widget->setValue(1, vec._y);
                widget->setValue(2, vec._z);
                break;
            }

            case iAnyType::iaVector4d:
            {
                auto widget = dynamic_cast<iUserControlVectorPtr>(_valueWidget);
                const auto &vec = value.getValue<iaVector4d>();
                widget->setValue(0, vec._x);
                widget->setValue(1, vec._y);
                widget->setValue(2, vec._z);
                widget->setValue(3, vec._w);
                break;
            }

            default:
                con_err("invalid type " << _valueWidget->getWidgetType());
        }
    }

    const iaString &iUserControlParameter::getName() const
    {
        return _nameTextEdit->getText();
    }

    void iUserControlParameter::setName(const iaString &name)
    {
        _nameTextEdit->setText(name);
    }

} // namespace igor