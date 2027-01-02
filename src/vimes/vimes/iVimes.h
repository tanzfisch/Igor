//
//   ______                                |\___/|  /\___/\
//  /\__  _\                               )     (  )     (
//  \/_/\ \/       __      ___    _ __    =\     /==\     /=
//     \ \ \     /'_ `\   / __`\ /\`'__\    )   (    )   (
//      \_\ \__ /\ \L\ \ /\ \L\ \\ \ \/    /     \   /   \
//      /\_____\\ \____ \\ \____/ \ \_\   |       | /     \
//  ____\/_____/_\/___L\ \\/___/___\/_/____\__  _/__\__ __/________________
//                 /\____/                   ( (       ))
//                 \/__/                      ) )     ((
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

#ifndef IGOR_VIMES_H
#define IGOR_VIMES_H

#include <vimes/iVimesConfig.h>
#include <vimes/iVimesReport.h>

#include <igor/resources/mesh/iMesh.h>
#include <igor/resources/model/iModel.h>
#include <igor/entities/iEntity.h>

namespace igor
{
    /*! mesh and model asset inspector

    Inspects loaded mesh and model data independently of the importer and
    produces a structured per-part report. Vimes never runs implicitly; callers
    invoke it explicitly from tools, tests, or editor actions.

    Checks performed (all configurable in iVimesConfig):
    - inward_faces: ray parity along each geometric face normal against the
      part's own triangles (odd hit count indicates an inward-facing triangle),
      supporting closed volumes, tori, and open tubes.
    - normal_winding_mismatch: vertex normals whose dot product with the
      geometric face normal falls below the configured threshold.
    - open_edges: welded topological edges incident to only one triangle.
    - non_manifold_edges: welded topological edges shared by more than two
      triangles.
    - degenerate_triangles: triangles with zero or near-zero area or collapsed
      welded vertices.
    - floating_parts: connected components whose minimum surface distance to
      every other component exceeds the configured threshold in millimetres.
    - mirrored_uvs: compares 2D UV triangle signed area against 3D winding
      according to iVimesConfig::_uvMirrorMode (default ExpectedNegative to
      match Igor's top-down texture coordinate convention).
    */
    class VIMES_API iVimes
    {
    public:
        /*! inspects all meshes in a loaded model

        param model loaded model whose meshes were kept in CPU memory (keepMesh=true)
        param config inspection configuration and thresholds
        param sidecar optional per-asset exception list
        eturns structured inspection report
        */
        static iVimesReport inspect(const iModelPtr &model,
                                    const iVimesConfig &config = iVimesConfig(),
                                    const iVimesSidecar &sidecar = iVimesSidecar());

        /*! inspects all meshes under an entity hierarchy

        param rootEntity root entity to traverse
        param assetName optional label for the report
        param config inspection configuration and thresholds
        param sidecar optional per-asset exception list
        eturns structured inspection report
        */
        static iVimesReport inspectEntity(iEntityPtr rootEntity,
                                          const iaString &assetName = "",
                                          const iVimesConfig &config = iVimesConfig(),
                                          const iVimesSidecar &sidecar = iVimesSidecar());

        /*! inspects a single loaded mesh

        param mesh loaded mesh with CPU raw data available (hasRawData() == true)
        param partName part name to use in the report
        param config inspection configuration and thresholds
        param sidecar optional per-asset exception list
        eturns structured inspection report
        */
        static iVimesReport inspectMesh(const iMeshPtr &mesh,
                                        const iaString &partName = "mesh",
                                        const iVimesConfig &config = iVimesConfig(),
                                        const iVimesSidecar &sidecar = iVimesSidecar());
    };
}

#endif // IGOR_VIMES_H
