// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/traversal/iEntityPrintTraverser.h>

#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iCameraComponent.h>

#include <iaux/system/iaConsole.h>

#include <regex>

namespace igor
{
    iEntityPrintTraverser::iEntityPrintTraverser(bool verbose)
        : _verbose(verbose)
    {
        setIgnoreInactive(false);
    }

    void iEntityPrintTraverser::preTraverse()
    {
        _prefixStack.clear();
        _stream.str(L"");
        _stream.clear();
    }

    static iaString cleanupTypeName(const iaString &text)
    {
        std::wstring mangled = text.getData();
        iaString result;

        // Skip leading and trailing character
        size_t pos = 1;
        size_t end = mangled.size() - 1;

        bool first = true;

        while (pos < end)
        {
            // Parse the number
            int len = 0;
            while (pos < end && iswdigit(mangled[pos]))
            {
                len = len * 10 + (mangled[pos] - L'0');
                ++pos;
            }

            // Get the name part
            if (pos + len > end)
            {
                break;
            }
            std::wstring part = mangled.substr(pos, len);
            pos += len;

            // Add to result
            if (!first)
            {
                result += L"::";
            }
            result += part.c_str();
            first = false;
        }

        return result;
    }

    /*! \returns true if given entity is the last child of it's parent (active children first, then inactive)
     */
    static bool isLastChild(iEntityPtr entity)
    {
        iEntityPtr parent = entity->hasParent() ? entity->getParent() : entity->getScene()->getRootEntity();
        if (parent == nullptr)
        {
            return true;
        }

        const auto &inactiveChildren = parent->getInactiveChildren();
        if (!inactiveChildren.empty())
        {
            return inactiveChildren.back() == entity;
        }

        const auto &children = parent->getChildren();
        return !children.empty() && children.back() == entity;
    }

    bool iEntityPrintTraverser::preOrderVisit(iEntityPtr entity)
    {
        const iaString prefix = _prefixStack.empty() ? iaString() : _prefixStack.back();
        const bool last = isLastChild(entity);
        const iaString childPrefix = prefix + (last ? "    " : "|   ");
        const bool hasChildren = !entity->getChildren().empty() || !entity->getInactiveChildren().empty();
        const iaString detailPrefix = childPrefix + (hasChildren ? "|   " : "    ");

        _stream << prefix << (last ? "`-- " : "|-- ")
                << entity->getID() << " \"" << entity->getName() << "\" "
                << (entity->isLocallyActive() ? "Active" : "Inactive")
                << (entity->isHierarchyDirty() ? " Dirty" : " Clean") << std::endl;

        for (const auto &compType : entity->getComponentTypes())
        {
            auto component = entity->getComponent(compType);
            con_assert(component != nullptr, "zero pointer");

            _stream << detailPrefix << cleanupTypeName(compType.name()) << " " << component->getID() << " " << component->getState() << std::endl;

            if (_verbose)
            {
                for (const auto &info : component->getInfo())
                {
                    _stream << detailPrefix << "      " << info << std::endl;
                }
            }
        }

        _prefixStack.push_back(childPrefix);
        return true;
    }

    void iEntityPrintTraverser::postOrderVisit(iEntityPtr entity)
    {
        con_assert(!_prefixStack.empty(), "prefix stack underflow");
        _prefixStack.pop_back();
    }

    void iEntityPrintTraverser::postTraverse()
    {
        con_assert(_prefixStack.empty(), "invalid indentation");
    }

    const iaString iEntityPrintTraverser::getOutput() const
    {
        return iaString(_stream.str().c_str());
    }

} // namespace igor