#ifndef USERCONTROL_COMPONENT_CHARACTER_CONTROLLER_H
#define USERCONTROL_COMPONENT_CHARACTER_CONTROLLER_H

#include "UserControlComponent.h"

/*! property editor for iCharacterControllerComponent
 */
class UserControlComponentCharacterController : public UserControlComponent
{
public:
    /*! init user control
     */
    UserControlComponentCharacterController(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent = nullptr);

    /*! does nothing
     */
    virtual ~UserControlComponentCharacterController() = default;

    /*! init ui
     */
    void onInit() override;

    /*! update ui with component data
     */
    void onUpdateUI() override;

    /*! update component with ui data
     */
    void onUpdateComponent() override;

private:
    iWidgetLineTextEditPtr _radius = nullptr;
    iWidgetLineTextEditPtr _height = nullptr;
    iWidgetLineTextEditPtr _maxSlopeAngle = nullptr;
    iWidgetLineTextEditPtr _stepHeight = nullptr;
    iWidgetLineTextEditPtr _skinWidth = nullptr;

    void onValueChanged(iWidgetPtr source);
    void onDestroyComponent(iEntityPtr entity) override;
};

#endif // USERCONTROL_COMPONENT_CHARACTER_CONTROLLER_H
