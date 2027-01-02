//
//   ______                                |\___/|  /\___/\
//  /\__  _\                               )     (  )     (
//  \/_/\ \/       __      ___    _ __    =\     /==\     /=
//     \ \ \     /'_ `\   / __`\ /\`'__\    )   (    )   (
//      \_\ \__ /\ \L\ \ /\ \L\ \\ \ \/    /     \   /   \
//      /\_____\\ \____ \\ \____/ \ \_\   |       | /     \
//  ____\/_____/_\/___L\ \\/___/___\/_/____\__  _/__\__ __/________________
//                 /\____/                   ( (       ))
//                 \_/__/                     ) )     ((
//                                           (_(       \)
//    (c) Copyright 2012-2026 by Martin A. Loga
//
// This library is free software; you can redistribute it and or modify it
// under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation; either version 3 of the License, or (at
// your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
// Lesser General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.If not, see <http://www.gnu.org/licenses/>.
//
// contact: igorgameengine@protonmail.com

#ifndef MICA_USERCONTROL_EMITTER_SELECTION_H
#define MICA_USERCONTROL_EMITTER_SELECTION_H

#include "../../../MicaDefines.h"

#include <igor/igor.h>
#include <igor/entities/components/iParticleSystemComponent.h>
#include <igor/entities/components/iParticleEmitterComponent.h>

#include <algorithm>
#include <atomic>
#include <vector>

using namespace iaux;
using namespace igor;

/*! collects and describes the particle emitters of a scene
 */
class ParticleEmitterSelection
{
public:
    /*! \returns the entity if it is in the scene and has a particle emitter component, otherwise nullptr

    \param scene the scene to search
    \param id the entity id
    */
    static iEntityPtr findEmitter(iEntityScenePtr scene, const iEntityID &id)
    {
        if (scene == nullptr ||
            !id.isValid())
        {
            return nullptr;
        }

        iEntityPtr entity = scene->getEntity(id);
        if (entity == nullptr ||
            entity->getComponent<iParticleEmitterComponent>() == nullptr)
        {
            return nullptr;
        }

        return entity;
    }

    /*! \returns every entity of the scene that has a particle emitter component, including inactive ones

    sorted by entity name and then by id
    \param scene the scene to search
    */
    static std::vector<iEntityPtr> collect(iEntityScenePtr scene)
    {
        std::vector<iEntityPtr> result;
        if (scene == nullptr)
        {
            return result;
        }

        std::vector<iEntityPtr> entities = scene->getEntities();
        iEntityPtr root = scene->getRootEntity();
        if (root != nullptr &&
            std::find(entities.begin(), entities.end(), root) == entities.end())
        {
            entities.push_back(root);
        }

        for (auto entity : entities)
        {
            if (entity != nullptr &&
                entity->getComponent<iParticleEmitterComponent>() != nullptr)
            {
                result.push_back(entity);
            }
        }

        std::sort(result.begin(), result.end(), [](iEntityPtr a, iEntityPtr b)
                  {
                      if (a->getName() == b->getName())
                      {
                          return static_cast<uint64>(a->getID()) < static_cast<uint64>(b->getID());
                      }
                      return a->getName() < b->getName();
                  });

        return result;
    }

    /*! \returns "None" for an invalid id, "name (id)" for an existing emitter, or "missing (id)" otherwise

    \param scene the scene containing the emitter
    \param id the emitter entity id
    */
    static iaString getLabel(iEntityScenePtr scene, const iEntityID &id)
    {
        if (!id.isValid())
        {
            return iaString("None");
        }

        iEntityPtr entity = findEmitter(scene, id);
        if (entity == nullptr)
        {
            return iaString("missing (") + id.toString() + iaString(")");
        }

        return entity->getName() + iaString(" (") + id.toString() + iaString(")");
    }

    /*! parses an emitter id, ignoring surrounding white space

    \param scene the scene the emitter must belong to
    \param text the id or a displayed "name (id)" label
    \param[out] id the parsed emitter id; unchanged if parsing fails
    \returns true if the text identifies an emitter in the scene
    */
    static bool parse(iEntityScenePtr scene, const iaString &text, iEntityID &id)
    {
        const iaString trimmed = iaString::trim(text);
        iaString candidate = trimmed;

        if (!iaUUID::isUUID(candidate))
        {
            const int64 open = trimmed.findLastOf(L'(');
            if (open == iaString::INVALID_POSITION ||
                trimmed.getLength() == 0 ||
                trimmed[trimmed.getLength() - 1] != L')')
            {
                return false;
            }
            candidate = trimmed.getSubString(open + 1, trimmed.getLength() - open - 2);
        }

        if (!iaUUID::isUUID(candidate))
        {
            return false;
        }

        const iEntityID parsed(candidate);
        if (findEmitter(scene, parsed) == nullptr)
        {
            return false;
        }

        id = parsed;
        return true;
    }

    /*! extracts a dragged entity from mime data

    \param scene the scene the emitter must belong to
    \param mimeData the mime data of the drag
    \param[out] id the emitter id; unchanged if the drag is not accepted
    \returns true if the drag carries an emitter entity of the given scene
    */
    static bool fromMimeData(iEntityScenePtr scene, const iMimeData &mimeData, iEntityID &id)
    {
        if (scene == nullptr ||
            !mimeData.hasEntityID() ||
            mimeData.getEntitySceneID() != scene->getID())
        {
            return false;
        }

        const iEntityID entityID = mimeData.getEntityID();
        if (findEmitter(scene, entityID) == nullptr)
        {
            return false;
        }

        id = entityID;
        return true;
    }
};

class UserControlEmitterSelection;

/*! select box showing the emitters, with keyboard copy and paste of the emitter id
 */
class WidgetEmitterSelectBox : public iWidgetSelectBox
{
public:
    /*! init select box

    \param owner the enclosing emitter selection control
    \param parent optional parent
    */
    WidgetEmitterSelectBox(UserControlEmitterSelection *owner, const iWidgetPtr parent = nullptr);

    /*! \returns true while the drop down list is open
     */
    bool isDropDownOpen() const;

    /*! sets whether the drop down list is open

    \param open true if open
    */
    void setDropDownOpen(bool open);

private:
    /*! enclosing control
     */
    UserControlEmitterSelection *_owner = nullptr;

    /*! true while the drop down list is open
     */
    bool _dropDownOpen = false;

    /*! handles copying and pasting the emitter id

    \param event the key event
    \returns true if the event was consumed
    */
    bool onKeyDown(const iEventKeyDown &event) override;

    /*! shows whether the dragged entity can be dropped

    \param drag the drag data
    */
    void onDragEnter(iDrag &drag) override;

    /*! shows whether the dragged entity can be dropped

    \param drag the drag data
    \param mousePos the current mouse pos
    */
    void onDragMove(iDrag &drag, const iaVector2f &mousePos) override;

    /*! assigns the dropped emitter

    \param drag the drag data
    \param mousePos the current mouse pos
    */
    void onDrop(const iDrag &drag, const iaVector2f &mousePos) override;

    /*! sets a compact size independent of the emitter names
     */
    void calcMinSize() override;
};

/*! button that pastes an emitter id from the clipboard
 */
class WidgetEmitterPasteButton : public iWidgetButton
{
public:
    /*! init button

    \param owner the enclosing emitter selection control
    \param parent optional parent
    */
    WidgetEmitterPasteButton(UserControlEmitterSelection *owner, const iWidgetPtr parent = nullptr);

private:
    /*! enclosing control
     */
    UserControlEmitterSelection *_owner = nullptr;

    /*! shows whether the dragged entity can be dropped

    \param drag the drag data
    */
    void onDragEnter(iDrag &drag) override;

    /*! shows whether the dragged entity can be dropped

    \param drag the drag data
    \param mousePos the current mouse pos
    */
    void onDragMove(iDrag &drag, const iaVector2f &mousePos) override;

    /*! assigns the dropped emitter

    \param drag the drag data
    \param mousePos the current mouse pos
    */
    void onDrop(const iDrag &drag, const iaVector2f &mousePos) override;
};

/*! chooses the emitter of a particle system from the current scene, from a pasted id or by dropping an entity
 */
class UserControlEmitterSelection : public iUserControl
{
public:
    /*! init control

    \param scene the scene of the particle system
    \param entity the entity carrying the particle system
    \param parent optional parent
    */
    UserControlEmitterSelection(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent = nullptr);

    /*! unregisters from entity events
     */
    virtual ~UserControlEmitterSelection();

    /*! rebuilds the list of emitters and shows the current emitter
     */
    void refreshEmitters();

    /*! \returns the select box
     */
    WidgetEmitterSelectBox *getSelectBox() const;

    /*! \returns the paste button
     */
    WidgetEmitterPasteButton *getPasteButton() const;

    /*! pastes an emitter id

    the current emitter stays unchanged if the text does not identify an emitter in the scene
    \param text the pasted text
    \returns true if an emitter was assigned
    */
    bool pasteEmitter(const iaString &text);

    /*! pastes the emitter id from the clipboard

    \returns true if an emitter was assigned
    */
    bool pasteFromClipboard();

    /*! copies the current emitter id to the clipboard
     */
    void copyToClipboard();

    /*! shows whether a drag can be dropped on this control

    \param drag the drag data
    */
    void checkDrag(iDrag &drag);

    /*! assigns the emitter carried by a dropped drag

    \param drag the drag data
    */
    void dropDrag(const iDrag &drag);

private:
    /*! scene of the particle system
     */
    iEntitySceneID _sceneID;

    /*! entity carrying the particle system
     */
    iEntityID _entityID;

    /*! select box listing the emitters
     */
    WidgetEmitterSelectBox *_selectBox = nullptr;

    /*! paste button
     */
    WidgetEmitterPasteButton *_pasteButton = nullptr;

    /*! emitter ids parallel to the select box entries
     */
    std::vector<iEntityID> _ids;

    /*! texts parallel to the select box entries
     */
    std::vector<iaString> _labels;

    /*! true when entities changed and the list needs to be rebuilt
     */
    std::atomic<bool> _dirty = false;

    /*! \returns the scene or nullptr
     */
    iEntityScenePtr getScene() const;

    /*! \returns the particle system component or nullptr
     */
    iParticleSystemComponent *getParticleSystem() const;

    /*! assigns an emitter to the particle system

    \param id the emitter id or an invalid id for none
    */
    void setEmitter(const iEntityID &id);

    /*! marks the list for rebuilding

    \param entity the changed entity
    */
    void onEntitiesChanged(iEntityPtr entity);

    /*! applies the selected entry
     */
    void onSelectionChanged(iWidgetPtr source);

    /*! refreshes the list before the drop down opens
     */
    void onSelectBoxOpen(iWidgetPtr source);

    /*! pastes from the clipboard
     */
    void onPasteClicked(iWidgetPtr source);

    /*! refreshes the list after entity changes
     */
    void onUpdate() override;

    /*! shows whether the dragged entity can be dropped

    \param drag the drag data
    */
    void onDragEnter(iDrag &drag) override;

    /*! shows whether the dragged entity can be dropped

    \param drag the drag data
    \param mousePos the current mouse pos
    */
    void onDragMove(iDrag &drag, const iaVector2f &mousePos) override;

    /*! assigns the dropped emitter

    \param drag the drag data
    \param mousePos the current mouse pos
    */
    void onDrop(const iDrag &drag, const iaVector2f &mousePos) override;
};

#endif // MICA_USERCONTROL_EMITTER_SELECTION_H
