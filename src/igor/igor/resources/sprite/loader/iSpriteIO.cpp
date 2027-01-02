#include <vector>
// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/resources/sprite/loader/iSpriteIO.h>

#include <igor/resources/sprite/iSprite.h>
#include <igor/resources/texture/iTexture.h>
#include <igor/resources/iResourceManager.h>
#include <igor/utils/iJsonUtil.h>

#include <iaux/system/iaFile.h>

namespace igor
{

    static bool isSprite(const iaString &filename)
    {
        iaFile file(filename);
        const iaString &fileExtension = file.getExtension();

        for (const auto &extension : IGOR_SUPPORTED_SPRITE_EXTENSIONS)
        {
            if (fileExtension == extension)
            {
                return true;
            }
        }

        return false;
    }

    bool iSpriteIO::read(const iaString &filename, iSpritePtr sprite)
    {
        if (!isSprite(filename))
        {
            con_err("not a sprite \"" << filename << "\"");
            return false;
        }

        sprite->_frames.clear();

        json data = iJsonUtil::parse(filename);

        if (!data.contains("sprite"))
        {
            con_err("incompatible data");
            return false;
        }
        json spriteJson = data["sprite"];

        if (spriteJson.contains("texture"))
        {
            sprite->_texture = iResourceManager::getInstance().loadResource<iTexture>(spriteJson["texture"].get<iaString>());
        }
        else
        {
            sprite->_texture = nullptr;
        }
        
        // TODO pixelPerUnit
        uint32 pixelPerUnit = iJsonUtil::getValue<uint32>(spriteJson, "pixelPerUnit", 1);

        if (!spriteJson.contains("frames"))
        {
            con_err("incompatible data");
            return false;
        }

        json frames = spriteJson["frames"];
        for (auto frame : frames)
        {
            if (!frame.contains("pos") ||
                !frame.contains("size") ||
                !frame.contains("pivot"))
            {
                continue;
            }

            iaVector2f pos = frame["pos"].get<iaVector2f>();
            iaVector2f size = frame["size"].get<iaVector2f>();
            iaVector2f pivot = frame["pivot"].get<iaVector2f>();

            bool pixel = iJsonUtil::getValue<bool>(frame, "pixel", false);

            sprite->addFrame(pos, size, pivot, pixel);
        }

        if (sprite->getFrameCount() == 0)
        {
            con_err("no frames defined for \"" << sprite->getInfo() << "\"");
            return false;
        }

        con_trace("loaded sprite \"" << sprite->getInfo() << "\" with " << sprite->getFrameCount() << " frames.");
        return true;
    }

    static void writeFrame(json &spriteJson, const iSprite::iFrame &frame)
    {
        spriteJson["pos"] = frame._rect.getTopLeft();
        spriteJson["size"] = frame._rect.getSize();
        spriteJson["pivot"] = frame._pivot;
        spriteJson["pixel"] = frame._pixel;
    }

    iaString iSpriteIO::serialize(iSpritePtr sprite)
    {
        try // for catching json exceptions
        {

            json framesJson = json::array();
            for (const auto &frame : sprite->_frames)
            {
                json spriteJson;
                writeFrame(spriteJson, frame);
                framesJson.push_back(spriteJson);
            }

            json spriteJson;
            if(sprite->getTexture() != nullptr)
            {
                if(sprite->getTexture()->getAlias().isEmpty())
                {
                    spriteJson["texture"] = sprite->getTexture()->getID();
                }
                else
                {
                    spriteJson["texture"] = sprite->getTexture()->getAlias();
                }
            }

            spriteJson["pixelPerUnit"] = (uint32)1; // TODO
            spriteJson["frames"] = framesJson;
            
            json dataJson;
            dataJson["sprite"] = spriteJson;

            return iaString(dataJson.dump(4).c_str());
        }
        catch (const std::exception &e)
        {
            con_err("Caught an exception: " << e.what());
        }
        catch (...)
        {
            con_err("Caught an unknown exception.");
        }

        return iaString();
    }

    bool iSpriteIO::write(const iaString &filename, iSpritePtr sprite)
    {
        char temp[2048];
        filename.getData(temp, 2048);

        std::ofstream stream;
        stream.open(temp);

        if (!stream.is_open())
        {
            con_err("can't open to write \"" << temp << "\"");
            return false;
        }

        const iaString text = serialize(sprite);
        std::vector<char> buffer(text.getUTF8Size() + 1);
        text.getUTF8(buffer.data(), buffer.size());
        stream << buffer.data();

        return true;
    }

} // namespace igor
