// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/resources/model/loader/iModelDataIOOBJ.h>

#include <igor/resources/iResourceManager.h>
#include <iaux/system/iaConsole.h>
#include <igor/resources/mesh/iMesh.h>
#include <igor/resources/material/iMaterial.h>
#include <igor/resources/shader/iShader.h>
#include <igor/entities/components/iMeshRenderComponent.h>
#include <igor/entities/iEntitySystemModule.h>

#include <iaux/system/iaFile.h>
using namespace iaux;

#include <math.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>

namespace igor
{

	iModelDataIOOBJ::iModelDataIOOBJ()
	{
		_name = iaString("Wavefront");
		_identifier = iaString("obj");

		iaString groupName = "mesh";
		groupName += iaString::toString(_nextID++);

		// create a valid section in case there is no groups defined in the obj file
		_currentGroups.push_back(groupName);
		_sections[groupName] = Section();
		_currentSections.push_back(groupName);

		// also create the default material which is expected by obj files
		_currentMaterial = "default";
		_materials[_currentMaterial] = OBJMaterial();
	}

	iModelDataIO *iModelDataIOOBJ::createInstance()
	{
		iModelDataIOOBJ *result = new iModelDataIOOBJ();
		return static_cast<iModelDataIO *>(result);
	}

	iEntitySceneID iModelDataIOOBJ::importData(const iParameters& parameters)
	{
		if (!readFile(parameters.getParameterValue<iaString>(IGOR_RESOURCE_PARAM_SOURCE, "")))
		{
			return iEntitySceneID::getInvalid();
		}

		iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("obj_model", iEntitySceneID::getInvalid(), false);
		iEntityPtr root = scene->createEntity("obj_root");

		for (auto section : _sections)
		{
			if(section.second._polygons.empty())
			{
				continue;
			}

			auto &meshBuilder = section.second._meshBuilder;
			meshBuilder.setJoinVertices(parameters.getParameterValue<bool>(IGOR_RESOURCE_PARAM_JOIN_VERTICES, true));
			meshBuilder.setKeepRawData(parameters.getParameterValue<bool>(IGOR_RESOURCE_PARAM_KEEP_MESH, false));

			// transfer polygons to mesh builder
			transferToMeshBuilder(section.second);

			// calc normals if needed
			if (!meshBuilder.hasNormals())
			{
				meshBuilder.calcNormals(true);
			}

			auto mesh = meshBuilder.createMesh();
			if (mesh == nullptr)
			{
				continue;
			}

			iEntityPtr meshEntity = scene->createEntity(section.first);
			meshEntity->setParent(root);

			iMaterialPtr mat = iResourceManager::getInstance().createResource<iMaterial>();
			auto material = getMaterial(section.second._materialName);
			const bool hasDiffuseMap = material != nullptr && material->_texture != "";
			mat->setShader(iResourceManager::getInstance().loadResource<iShader>(
				hasDiffuseMap ? "igor_shader_material_default_textured" : "igor_shader_material_default"));
			if (material != nullptr)
			{
				mat->setAmbient(material->_ambient);
				mat->setDiffuse(material->_diffuse);
				mat->setSpecular(material->_specular);
				mat->setShininess(material->_shininess);

				if (material->_texture != "")
				{
					const iaString &textureBase = _pathOfMaterialFile.isEmpty() ? _pathOfModel : _pathOfMaterialFile;
					iParameters textureParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_TEXTURE},
											   {IGOR_RESOURCE_PARAM_SOURCE, joinPath(textureBase, material->_texture)}});
					mat->setTexture(iResourceManager::getInstance().loadResource<iTexture>(textureParams), 0);
				}
			}

			auto *meshComp = meshEntity->addComponent(new iMeshRenderComponent());
			meshComp->addMesh(mesh, mat);
		}

		return scene->getID();
	}

	void iModelDataIOOBJ::transferToMeshBuilder(Section &section)
	{
		auto polygons = section._polygons;
		auto &meshBuilder = section._meshBuilder;

		for (auto polygon : polygons)
		{
			bool hasNormals = polygon._vertexes[0]._vn != -1 ? true : false;
			bool hasTexCoord = polygon._vertexes[0]._t != -1 ? true : false;

			// asuming poly is a triangle fan
			for (uint32 j = 0; j < polygon._vertexes.size() - 2; j++)
			{
				uint32 a = meshBuilder.addVertex(_vertexes[polygon._vertexes[0]._v]);
				uint32 b = meshBuilder.addVertex(_vertexes[polygon._vertexes[j + 1]._v]);
				uint32 c = meshBuilder.addVertex(_vertexes[polygon._vertexes[j + 2]._v]);

				if (hasNormals)
				{
					meshBuilder.setNormal(a, _normals[polygon._vertexes[0]._vn]);
					meshBuilder.setNormal(b, _normals[polygon._vertexes[j + 1]._vn]);
					meshBuilder.setNormal(c, _normals[polygon._vertexes[j + 2]._vn]);
				}

				if (hasTexCoord)
				{
					meshBuilder.setTexCoord(a, _texcoord[polygon._vertexes[0]._t], 0);
					meshBuilder.setTexCoord(b, _texcoord[polygon._vertexes[j + 1]._t], 0);
					meshBuilder.setTexCoord(c, _texcoord[polygon._vertexes[j + 2]._t], 0);
				}

				meshBuilder.addTriangle(a, b, c);
			}
		}
	}

	bool iModelDataIOOBJ::analyseAttributes(std::vector<iaString> &attributes)
	{
		if (attributes.size() == 0)
		{
			return true;
		}

		if (attributes[0] == "v") // vertex
		{
			return readVertex(attributes);
		}
		else if (attributes[0] == "vt") // texcoord
		{
			return readTexcoord(attributes);
		}
		else if (attributes[0] == "vn") // normal
		{
			return readNormal(attributes);
		}
		else if (attributes[0] == "f") // face
		{
			return readFace(attributes);
		}
		else if (attributes[0] == "g") // use groups
		{
			return readGroup(attributes);
		}
		else if (attributes[0] == "o") // interpret objects as groups
		{
			return readGroup(attributes);
		}
		else if (attributes[0] == "usemtl") // use material
		{
			return readUseMaterial(attributes);
		}
		else if (attributes[0] == "mtllib") // load material lib
		{
			if (attributes.size() != 2)
				return false;
			return readMaterialFile(joinPath(_pathOfModel, attributes[1]));
		}
		else if (attributes[0] == "newmtl") // new material
		{
			return readMaterial(attributes);
		}
		else if (attributes[0] == "Ns") //?
		{
			return readShininess(attributes);
		}
		else if (attributes[0] == "d") //?
		{
		}
		else if (attributes[0] == "Ni") //?
		{
		}
		else if (attributes[0] == "illum") //?
		{
		}
		else if (attributes[0] == "Ka") // ambient
		{
			return readAmbient(attributes);
		}
		else if (attributes[0] == "Kd") // diffuse
		{
			return readDiffuse(attributes);
		}
		else if (attributes[0] == "Ks") // specular
		{
			return readSpecular(attributes);
		}
		else if (attributes[0] == "map_Kd") // diffuse texture
		{
			return readTexture(attributes);
		}

		return true;
	}

	bool iModelDataIOOBJ::readShininess(std::vector<iaString> &attributes)
	{
		con_assert(attributes.size() == 2, "invalid count of attributes");

		if (_materials.size() <= 0)
		{
			return false;
		}

		_materials[_currentMaterial]._shininess = (float32)iaString::toFloat(attributes[1]);

		return true;
	}

	bool iModelDataIOOBJ::readAmbient(std::vector<iaString> &attributes)
	{
		con_assert(attributes.size() == 4, "invalid count of attributes");

		if (_materials.size() <= 0)
		{
			return false;
		}

		_materials[_currentMaterial]._ambient._r = (float32)iaString::toFloat(attributes[1]);
		_materials[_currentMaterial]._ambient._g = (float32)iaString::toFloat(attributes[2]);
		_materials[_currentMaterial]._ambient._b = (float32)iaString::toFloat(attributes[3]);

		return true;
	}

	bool iModelDataIOOBJ::readDiffuse(std::vector<iaString> &attributes)
	{
		con_assert(attributes.size() == 4, "invalid count of attributes");

		if (_materials.size() <= 0)
		{
			return false;
		}

		_materials[_currentMaterial]._diffuse._r = (float32)iaString::toFloat(attributes[1]);
		_materials[_currentMaterial]._diffuse._g = (float32)iaString::toFloat(attributes[2]);
		_materials[_currentMaterial]._diffuse._b = (float32)iaString::toFloat(attributes[3]);
		return true;
	}

	bool iModelDataIOOBJ::readSpecular(std::vector<iaString> &attributes)
	{
		con_assert(attributes.size() == 4, "invalid count of attributes");

		if (_materials.size() <= 0)
		{
			return false;
		}

		_materials[_currentMaterial]._specular._r = (float32)iaString::toFloat(attributes[1]);
		_materials[_currentMaterial]._specular._g = (float32)iaString::toFloat(attributes[2]);
		_materials[_currentMaterial]._specular._b = (float32)iaString::toFloat(attributes[3]);
		return true;
	}

	bool iModelDataIOOBJ::readTexture(std::vector<iaString> &attributes)
	{
		con_assert(attributes.size() == 2, "invalid count of attributes");

		if (_materials.size() <= 0)
		{
			return false;
		}

		_materials[_currentMaterial]._texture = attributes[1];
		return true;
	}

	bool iModelDataIOOBJ::readMaterialFile(iaString filename)
	{
		std::ifstream file;
		if (iaPath::exists(filename))
		{
			iaString path = iResourceManager::getInstance().resolvePath(filename);
			_pathOfMaterialFile = iaPath(path).getParentPath();
			char temp[1024];
			path.getData(temp, 1024);
			file.open(temp, std::ifstream::in);
			std::vector<iaString> attributes;

			if (file.is_open())
			{
				std::string line;

				while (getline(file, line, '\n'))
				{
					attributes.clear();

					iaString result(line.c_str());
					result.split(L" \n\r\t", attributes);
					analyseAttributes(attributes);
				}

				file.close();

				return true;
			}
		}

		return false;
	}

	bool iModelDataIOOBJ::readMaterial(std::vector<iaString> &attributes)
	{
		con_assert(attributes.size() >= 2, "invalid count of attributes");

		_currentMaterial = attributes[1];
		_materials[_currentMaterial] = OBJMaterial();

		return true;
	}

	bool iModelDataIOOBJ::readGroup(std::vector<iaString> &attributes)
	{
		_currentSections.clear();
		_currentGroups.clear();
		_currentMaterial.clear();

		auto iterAttribute = attributes.begin();
		iterAttribute++;

		while (iterAttribute != attributes.end())
		{
			iaString groupName = (*iterAttribute);

			if (groupName == "(null)")
			{
				groupName = "mesh";
				groupName += iaString::toString(_nextID++);
			}

			auto iter = _sections.find(groupName);
			if (iter == _sections.end())
			{
				_sections[groupName] = Section();
			}

			_currentGroups.push_back(groupName);
			_currentSections.push_back(groupName);

			iterAttribute++;
		}

		return true;
	}

	bool iModelDataIOOBJ::readUseMaterial(std::vector<iaString> &attributes)
	{
		con_assert(attributes.size() == 2, "invalid count of attributes");

		if (attributes.size() != 2)
			return false;

		auto iter = _materials.find(attributes[1]);
		if (iter != _materials.end())
		{
			if (_currentMaterial != iter->first)
			{
				_currentMaterial = iter->first;
				_currentSections.clear();

				for (auto groupName : _currentGroups)
				{
					iaString sectionName = groupName;
					sectionName += "_";
					sectionName += _currentMaterial;

					auto iter = _sections.find(sectionName);
					if (iter == _sections.end())
					{
						_sections[sectionName] = Section();
						_sections[sectionName]._materialName = _currentMaterial;
					}

					_currentSections.push_back(sectionName);
				}
			}

			return true;
		}

		return false;
	}

	bool iModelDataIOOBJ::readFace(std::vector<iaString> &attributes)
	{
		OBJPolygon polygon;

		// create polygon
		for (uint32 i = 1; i < attributes.size(); i++)
		{
			polygon._vertexes.push_back(readVertex(attributes[i]));
		}

		// add polygon to current groups
		for (auto sectionName : _currentSections)
		{
			_sections[sectionName]._polygons.push_back(polygon);
		}

		return true;
	}

	iModelDataIOOBJ::OBJVertex iModelDataIOOBJ::readVertex(iaString attributes)
	{
		OBJVertex result;
		result._v = 0;
		result._t = -1;
		result._vn = -1;

		std::vector<iaString> values;
		attributes.split("/", values, iaStringSplitMode::RetriveAllEmpties);

		con_assert(values.size() < 4, "corrupt value count");
		con_assert(values.size() > 0, "corrupt value count");

		if (values[0] != "")
		{
			result._v = iaString::toInt(values[0]) - 1;
			con_assert(result._v >= 0, "out of range");
			con_assert(result._v < _vertexes.size(), "out of range");
		}

		if (values.size() > 1 &&
			values[1] != "")
		{
			result._t = iaString::toInt(values[1]) - 1;
			con_assert(result._t >= 0, "out of range");
			con_assert(result._t < _texcoord.size(), "out of range");
		}

		if (values.size() > 2 &&
			values[2] != "")
		{
			result._vn = iaString::toInt(values[2]) - 1;
			con_assert(result._vn >= 0, "out of range");
			con_assert(result._vn < _normals.size(), "out of range");
		}

		return result;
	}

	bool iModelDataIOOBJ::readVertex(std::vector<iaString> &attributes)
	{

		con_assert(attributes.size() >= 4, "invalid attributes count");

		iaVector3f result;
		result[0] = (float32)iaString::toFloat(attributes[1]);
		result[1] = (float32)iaString::toFloat(attributes[2]);
		result[2] = (float32)iaString::toFloat(attributes[3]);
		_vertexes.push_back(result);
		return true;
	}

	bool iModelDataIOOBJ::readTexcoord(std::vector<iaString> &attributes)
	{
		con_assert(attributes.size() >= 3, "invalid attributes count");

		iaVector2f result;
		result[0] = (float32)iaString::toFloat(attributes[1]);
		result[1] = 1.0f - (float32)iaString::toFloat(attributes[2]);
		_texcoord.push_back(result);
		return true;
	}

	bool iModelDataIOOBJ::readNormal(std::vector<iaString> &attributes)
	{
		con_assert(attributes.size() >= 4, "invalid attributes count");

		iaVector3f result;
		result[0] = (float32)iaString::toFloat(attributes[1]);
		result[1] = (float32)iaString::toFloat(attributes[2]);
		result[2] = (float32)iaString::toFloat(attributes[3]);
		_normals.push_back(result);
		return true;
	}

	iaString iModelDataIOOBJ::joinPath(const iaString &folder, const iaString &file)
	{
		if (folder.isEmpty() || iaPath::directoryIsAbsolute(file))
		{
			return file;
		}

		iaString joined = folder;
		if (joined[joined.getLength() - 1] != IGOR_PATHSEPARATOR)
		{
			joined += IGOR_PATHSEPARATOR;
		}
		joined += file;

		std::filesystem::path normalized(joined.getData());
		return iaString(normalized.lexically_normal().c_str());
	}

	bool iModelDataIOOBJ::readFile(const iaString &filename)
	{
		iaPath path(filename);
		_pathOfModel = path.getParentPath();

		std::ifstream fileStream;
		char temp[1024];
		filename.getData(temp, 1024);
		fileStream.open(temp, std::ifstream::in);
		std::vector<iaString> attributes;

		if (fileStream.is_open())
		{
			std::string line;

			while (getline(fileStream, line, '\n'))
			{
				attributes.clear();
				iaString result(line.c_str());
				result.split(L" \n\r\t", attributes);
				analyseAttributes(attributes);
			}

			fileStream.close();
		}
		else
			return false;

		return true;
	}

	iModelDataIOOBJ::OBJMaterial *iModelDataIOOBJ::getMaterial(const iaString &materialName)
	{
		if (materialName.isEmpty())
		{
			return nullptr;
		}

		auto iter = _materials.find(materialName);
		if (iter == _materials.end())
		{
			return nullptr;
		}

		return &(iter->second);
	}

	iaVector3f *iModelDataIOOBJ::getVertex(uint32 index)
	{
		if (index >= _vertexes.size())
			return 0;
		return &_vertexes[index];
	}

	iaVector3f *iModelDataIOOBJ::getNormal(uint32 index)
	{
		if (index >= _normals.size())
			return 0;
		return &_normals[index];
	}

	iaVector2f *iModelDataIOOBJ::getTexCoord(uint32 index)
	{
		if (index >= _texcoord.size())
			return 0;
		return &_texcoord[index];
	}

	uint32 iModelDataIOOBJ::getMaterialCount()
	{
		return static_cast<uint32>(_materials.size());
	}

	uint32 iModelDataIOOBJ::getVertexCount()
	{
		return static_cast<uint32>(_vertexes.size());
	}

	uint32 iModelDataIOOBJ::getNormalCount()
	{
		return static_cast<uint32>(_normals.size());
	}

	uint32 iModelDataIOOBJ::getTexCoordCount()
	{
		return static_cast<uint32>(_texcoord.size());
	}

} // namespace igor
