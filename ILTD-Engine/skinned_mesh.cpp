#include "misc.h"
#include "skinned_mesh.h"
#include <sstream>
#include <functional>
#include "shader.h"
#include "filesystem"
#include "static_mesh.h"
#include "texture.h"
#include "fstream"

using namespace DirectX; 

struct bone_influence {
    uint32_t bone_index;
    float bone_weight;
};
using bone_influence_per_control_point = std::vector<bone_influence>;

inline XMFLOAT4X4 to_xmfloat4x4(const FbxAMatrix& fbxamatrix) {
    XMFLOAT4X4 xmfloat4x4; 
    for (int row = 0; row < 4; ++row) {
        for (int column = 0; column < 4; ++column) {
               
            xmfloat4x4.m[row][column] = static_cast<float>(fbxamatrix[row][column]); 
        }
    }
    return xmfloat4x4; 
}

inline XMFLOAT3 to_xmfloat3(const FbxDouble3& fbxdouble3) {
    XMFLOAT3 xmfloat3; 
    xmfloat3.x = static_cast<float>(fbxdouble3[0]); 
    xmfloat3.y = static_cast<float>(fbxdouble3[1]);
    xmfloat3.z = static_cast<float>(fbxdouble3[2]);
    return xmfloat3; 
}

inline XMFLOAT4 to_xmfloat4(const FbxDouble4& fbxdouble4) {
    XMFLOAT4 xmfloat4; 
    xmfloat4.x = static_cast<float>(fbxdouble4[0]); 
    xmfloat4.y = static_cast<float>(fbxdouble4[1]); 
    xmfloat4.z = static_cast<float>(fbxdouble4[2]); 
    xmfloat4.w = static_cast<float>(fbxdouble4[3]); 
    return xmfloat4; 
}

//void fetch_bone_influences(const FbxMesh* fbx_mesh, std::vector<bone_influence_per_control_point>& bone_influences) {
//    const int control_points_count{ fbx_mesh->GetControlPointsCount() };
//    bone_influences.resize(control_points_count);
//
//    const int skin_count{ fbx_mesh->GetDeformerCount(FbxDeformer::eSkin) };
//    for (int skin_index = 0; skin_index < skin_count; ++skin_index) {
//        const FbxSkin* fbx_skin{
//            static_cast<FbxSkin*>(fbx_mesh->GetDeformer(skin_index, FbxDeformer::eSkin))
//        };
//
//        const int cluster_count{ fbx_skin->GetClusterCount() };
//        for (int cluster_index = 0; cluster_index < cluster_count; ++cluster_index) {
//            const FbxCluster* fbx_cluster{ fbx_skin->GetCluster(cluster_index) };
//            const int control_point_indices_count{ fbx_cluster->GetControlPointIndicesCount() };
//            for (int control_points_indices_index = 0; control_points_indices_index < control_point_indices_count; ++control_points_indices_index) {
//                int control_point_index{ fbx_cluster->GetControlPointIndices()[control_points_indices_index] };
//                double control_point_weight{ fbx_cluster->GetControlPointWeights()[control_points_indices_index] };
//                bone_influence& bone_influence{ bone_influences.at(control_point_index).emplace_back() };
//                bone_influence.bone_index = static_cast<uint32_t>(cluster_index);
//                bone_influence.bone_weight = static_cast<float>(control_point_weight);
//            }
//        }
//    }
//}


void fetch_bone_influences(const FbxMesh * fbx_mesh,
    std::vector<bone_influence_per_control_point>&bone_influences)
    {
    const int control_points_count{ fbx_mesh->GetControlPointsCount() };
    bone_influences.resize(control_points_count);
    
    const int skin_count{ fbx_mesh->GetDeformerCount(FbxDeformer::eSkin) };
for (int skin_index = 0; skin_index < skin_count; ++skin_index)
    {
    const FbxSkin * fbx_skin
        { static_cast<FbxSkin*>(fbx_mesh->GetDeformer(skin_index, FbxDeformer::eSkin)) };
    
    const int cluster_count{ fbx_skin->GetClusterCount() };
    for (int cluster_index = 0; cluster_index < cluster_count; ++cluster_index)
        {
        const FbxCluster * fbx_cluster{ fbx_skin->GetCluster(cluster_index) };
        
        const int control_point_indices_count{ fbx_cluster->GetControlPointIndicesCount() };
        for (int control_point_indices_index = 0; control_point_indices_index < control_point_indices_count;
            ++control_point_indices_index)
            {
            int control_point_index{ fbx_cluster->GetControlPointIndices()[control_point_indices_index] };
            double control_point_weight
                { fbx_cluster->GetControlPointWeights()[control_point_indices_index] };
            bone_influence & bone_influence{ bone_influences.at(control_point_index).emplace_back() };
            bone_influence.bone_index = static_cast<uint32_t>(cluster_index);
            bone_influence.bone_weight = static_cast<float>(control_point_weight);
            }
        }
    }
}

void skinned_mesh::fetch_materials(FbxScene* fbx_scene, std::unordered_map<uint64_t, material>& materials) {
    const size_t node_count{ scene_view.nodes.size() };
    for (size_t node_index = 0; node_index < node_count; ++node_index) {
        const scene::node& node{ scene_view.nodes.at(node_index) };
        const FbxNode* fbx_node{ fbx_scene->FindNodeByName(node.name.c_str()) };
        const int materail_count{ fbx_node->GetMaterialCount() };
        for (int material_index = 0; material_index < materail_count; ++material_index) {
            const FbxSurfaceMaterial* fbx_material{ fbx_node->GetMaterial(material_index) };

            material material;
            material.name = fbx_material->GetName();
            material.unique_id = fbx_material->GetUniqueID();
            FbxProperty fbx_property;
            fbx_property = fbx_material->FindProperty(FbxSurfaceMaterial::sDiffuse);
            FbxProperty property; 
            property = fbx_material->FindProperty(FbxSurfaceMaterial::sNormalMap); 
           
            if (fbx_property.IsValid()) {
                const FbxDouble3 color{ fbx_property.Get<FbxDouble3>() };
                material.Kd.x = static_cast<float>(color[0]);
                material.Kd.y = static_cast<float>(color[1]);
                material.Kd.z = static_cast<float>(color[2]);
                material.Kd.w = 1.0f;

                const FbxFileTexture* fbx_texture{ fbx_property.GetSrcObject<FbxFileTexture>() };
                material.texture_filenames[0] = fbx_texture ? fbx_texture->GetRelativeFileName() : "";
            }

            if (property.IsValid()) {
                const FbxFileTexture* file_texture{ property.GetSrcObject<FbxFileTexture>() };
                material.texture_filenames[1] = file_texture ? file_texture->GetRelativeFileName() : "";
            }
            materials.emplace(material.unique_id, std::move(material));
        }
    }
}

void skinned_mesh::fetch_skeleton(FbxMesh* fbx_mesh, skeleton& bind_pose) {
    const int deformer_count = fbx_mesh->GetDeformerCount(FbxDeformer::eSkin);
    for (int deformer_index = 0; deformer_index < deformer_count; ++deformer_index) {
        FbxSkin* skin = static_cast<FbxSkin*>(fbx_mesh->GetDeformer(deformer_index, FbxDeformer::eSkin));
        const int cluster_count = skin->GetClusterCount();
        bind_pose.bones.resize(cluster_count);
        for (int cluster_index = 0; cluster_index < cluster_count; ++cluster_index) {
            FbxCluster* cluster = skin->GetCluster(cluster_index);

            skeleton::bone& bone{ bind_pose.bones.at(cluster_index) };
            bone.name = cluster->GetLink()->GetName();
            bone.unique_id = cluster->GetLink()->GetUniqueID();
            bone.parent_index = bind_pose.indexof(cluster->GetLink()->GetParent()->GetUniqueID());

            bone.noded_index = scene_view.indexof(bone.unique_id);

            FbxAMatrix reference_global_init_position;
            cluster->GetTransformMatrix(reference_global_init_position);

            FbxAMatrix cluster_global_init_position;
            cluster->GetTransformLinkMatrix(cluster_global_init_position);
            bone.offset_transform = to_xmfloat4x4(cluster_global_init_position.Inverse() * reference_global_init_position);
        }
    }
}

void skinned_mesh::fetch_animation(FbxScene* fbx_scene, std::vector<animation>& animation_clips, float sampling_rate) {
    FbxArray<FbxString*> animation_stack_names; 
    fbx_scene->FillAnimStackNameArray(animation_stack_names); 
    const int animation_stack_count{ animation_stack_names.GetCount() }; 
    for (int animation_stack_index = 0; animation_stack_index < animation_stack_count; ++animation_stack_index) {
        animation& animation_clip{ animation_clips.emplace_back() }; 
        animation_clip.name = animation_stack_names[animation_stack_index]->Buffer(); 

        FbxAnimStack* animation_stack{ fbx_scene->FindMember<FbxAnimStack>(animation_clip.name.c_str()) };
        fbx_scene->SetCurrentAnimationStack(animation_stack); 

        const FbxTime::EMode time_mode{ fbx_scene->GetGlobalSettings().GetTimeMode() }; 
        FbxTime one_second; 
        one_second.SetTime(0, 0, 1, 0, 0, time_mode); 
        animation_clip.sampling_rate = sampling_rate > 0 ? sampling_rate : static_cast<float>(one_second.GetFrameRate(time_mode));
        const FbxTime sampling_interval{
            static_cast<FbxLongLong>(one_second.Get() / animation_clip.sampling_rate) }; 
        const FbxTakeInfo* take_info{ fbx_scene->GetTakeInfo(animation_clip.name.c_str()) }; 
        const FbxTime start_time{ take_info->mLocalTimeSpan.GetStart() }; 
        const FbxTime stop_time{ take_info->mLocalTimeSpan.GetStop() }; 
        for (FbxTime time = start_time; time < stop_time; time += sampling_interval) {
            animation::keyframe& keyframe{ animation_clip.sequence.emplace_back() }; 

            const size_t node_count{ scene_view.nodes.size() }; 
            keyframe.nodes.resize(node_count); 
            for (size_t node_index = 0; node_index < node_count; ++node_index) {
                FbxNode* fbx_node{ fbx_scene->FindNodeByName(scene_view.nodes.at(node_index).name.c_str()) };
                if (fbx_node) {
                    animation::keyframe::node& node{ keyframe.nodes.at(node_index) };
                    node.global_transform = to_xmfloat4x4(fbx_node->EvaluateGlobalTransform(time));
                    const FbxAMatrix& local_transfoorm{ fbx_node->EvaluateLocalTransform(time) };
                    node.scaling = to_xmfloat3(local_transfoorm.GetS());
                    node.rotation = to_xmfloat4(local_transfoorm.GetQ());
                    node.translation = to_xmfloat3(local_transfoorm.GetT());
                
                }
            }
        }
    }
    for (int animation_stack_index = 0; animation_stack_index < animation_stack_count; ++animation_stack_index) {
        delete animation_stack_names[animation_stack_index]; 
    }
}

void skinned_mesh::fetch_meshes(FbxScene* fbx_scene, std::vector<mesh>& meshes) {
    
    for (const scene::node& node : scene_view.nodes) {
        if (node.attribute != FbxNodeAttribute::EType::eMesh) {
            continue;
        }

        FbxNode* fbx_node{ fbx_scene->FindNodeByName(node.name.c_str()) };
        FbxMesh* fbx_mesh{ fbx_node->GetMesh() };

        mesh& mesh{ meshes.emplace_back() };
        mesh.unique_id = fbx_mesh->GetNode()->GetUniqueID();
        mesh.name = fbx_mesh->GetNode()->GetName();
        mesh.node_index = scene_view.indexof(mesh.unique_id);
        mesh.defualt_global_transform = to_xmfloat4x4(fbx_mesh->GetNode()->EvaluateGlobalTransform()); 

        std::vector<bone_influence_per_control_point> bone_influences; 
        fetch_bone_influences(fbx_mesh, bone_influences); 
        fetch_skeleton(fbx_mesh, mesh.bind_pose);
        std::vector<mesh::subset>& subsets{ mesh.subsets };
        const int material_count{ fbx_mesh->GetNode()->GetMaterialCount() };
        subsets.resize(material_count > 0 ? material_count : 1);
        for (int material_index = 0; material_index < material_count; ++material_index) {
            const FbxSurfaceMaterial* fbx_material{ fbx_mesh->GetNode()->GetMaterial(material_index) };
            subsets.at(material_index).material_name = fbx_material->GetName();
            subsets.at(material_index).material_unique_id = fbx_material->GetUniqueID();


        }

        if (material_count == 0) { // Handle no material case
            mesh.subsets[0].material_name = "Default Material";
            mesh.subsets[0].material_unique_id = 0; // No valid material ID
        }
        if (material_count > 0) {
            const int polygon_count{ fbx_mesh->GetPolygonCount() };
            for (int polygon_index = 0; polygon_index < polygon_count; ++polygon_index) {
                const int material_index{
                    fbx_mesh->GetElementMaterial()->GetIndexArray().GetAt(polygon_index) };
                subsets.at(material_index).index_count += 3;
            }
            uint32_t offset{ 0 };
            for (mesh::subset& subset : subsets) {
                subset.start_index_location = offset;
                offset += subset.index_count;
                subset.index_count = 0;
            }
        }

      


        const int polygon_count{ fbx_mesh->GetPolygonCount() };
        mesh.vertices.resize(polygon_count * 3LL);
        mesh.indices.resize(polygon_count * 3LL);

        FbxStringList uv_names;
        fbx_mesh->GetUVSetNames(uv_names);
        const FbxVector4* contol_points{ fbx_mesh->GetControlPoints() };
        for (int polygon_index = 0; polygon_index < polygon_count; ++polygon_index) {
            const int material_index{ material_count > 0 ? fbx_mesh->GetElementMaterial()->GetIndexArray().GetAt(polygon_index) : 0 }; 
            mesh::subset& subset{ subsets.at(material_index) }; 
            const uint32_t offset{ subset.start_index_location + subset.index_count }; 
            for (int position_in_polygon = 0; position_in_polygon < 3; ++position_in_polygon) {
                const int vertex_index{ polygon_index * 3 + position_in_polygon };

                vertex vertex;
                const int polygon_vertex{ fbx_mesh->GetPolygonVertex(polygon_index, position_in_polygon) };
                vertex.position.x = static_cast<float>(contol_points[polygon_vertex][0]);
                vertex.position.y = static_cast<float>(contol_points[polygon_vertex][1]);
                vertex.position.z = static_cast<float>(contol_points[polygon_vertex][2]);

                const bone_influence_per_control_point & influences_per_control_point
                    { bone_influences.at(polygon_vertex) };
                for (size_t influence_index = 0; influence_index < influences_per_control_point.size();
                    ++influence_index)
                    {
                    if (influence_index < MAX_BONE_INFLUENCES)
                        {
                        vertex.bone_weights[influence_index] =
                            influences_per_control_point.at(influence_index).bone_weight;
                        vertex.bone_indices[influence_index] =
                            influences_per_control_point.at(influence_index).bone_index;
                        }
                    }

                if (fbx_mesh->GetElementNormalCount() > 0) {
                    FbxVector4 normal;
                    fbx_mesh->GetPolygonVertexNormal(polygon_index, position_in_polygon, normal);
                    vertex.normal.x = static_cast<float>(normal[0]);
                    vertex.normal.y = static_cast<float>(normal[1]);
                    vertex.normal.z = static_cast<float>(normal[2]);
                }
                if (fbx_mesh->GetElementUVCount() > 0) {
                    FbxVector2 uv;
                    bool unmapped_uv;
                    fbx_mesh->GetPolygonVertexUV(polygon_index, position_in_polygon, uv_names[0], uv, unmapped_uv);
                    vertex.texcoord.x = static_cast<float>(uv[0]);
                    vertex.texcoord.y = 1.0f - static_cast<float>(uv[1]);
                }

                if (fbx_mesh->GenerateTangentsData(0, false)) {
                    const FbxGeometryElementTangent* tangent = fbx_mesh->GetElementTangent(0);
                    vertex.tangent.x = static_cast<float>(tangent->GetDirectArray().GetAt(vertex_index)[0]);
                    vertex.tangent.y = static_cast<float>(tangent->GetDirectArray().GetAt(vertex_index)[1]);
                    vertex.tangent.z = static_cast<float>(tangent->GetDirectArray().GetAt(vertex_index)[2]);
                    vertex.tangent.w = static_cast<float>(tangent->GetDirectArray().GetAt(vertex_index)[3]);
                }
                mesh.vertices.at(vertex_index) = std::move(vertex);
                //mesh.indices.at(vertex_index) = vertex_index;
                mesh.indices.at(static_cast<size_t>(offset) + position_in_polygon) = vertex_index; 
                subset.index_count++;
            }
        }

        for (const vertex& v : mesh.vertices) {
            mesh.bounding_box[0].x = std::min<float>(mesh.bounding_box[0].x, v.position.x);
            mesh.bounding_box[0].y = std::min<float>(mesh.bounding_box[0].y, v.position.y);
            mesh.bounding_box[0].z = std::min<float>(mesh.bounding_box[0].z, v.position.z);
            mesh.bounding_box[1].x = std::max<float>(mesh.bounding_box[1].x, v.position.x);
            mesh.bounding_box[1].y = std::max<float>(mesh.bounding_box[1].y, v.position.y);
            mesh.bounding_box[1].z = std::max<float>(mesh.bounding_box[1].z, v.position.z);
        }
    }
}



void skinned_mesh::create_com_objects(ID3D11Device* device, const char* fbx_filename) {
    for (mesh& mesh : meshes) {
        HRESULT hr{ S_OK };
        D3D11_BUFFER_DESC buffer_desc{};
        D3D11_SUBRESOURCE_DATA subresource_data{};
        buffer_desc.ByteWidth = static_cast<UINT>(sizeof(vertex) * mesh.vertices.size());
        buffer_desc.Usage = D3D11_USAGE_DEFAULT;
        buffer_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        buffer_desc.CPUAccessFlags = 0;
        buffer_desc.MiscFlags = 0;
        buffer_desc.StructureByteStride = 0;
        subresource_data.pSysMem = mesh.vertices.data();
        subresource_data.SysMemPitch = 0;
        subresource_data.SysMemSlicePitch = 0;
        hr = device->CreateBuffer(&buffer_desc, &subresource_data, mesh.vertex_buffer.ReleaseAndGetAddressOf());
        _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

        buffer_desc.ByteWidth = static_cast<UINT>(sizeof(uint32_t) * mesh.indices.size());
        buffer_desc.Usage = D3D11_USAGE_DEFAULT;
        buffer_desc.BindFlags = D3D11_BIND_INDEX_BUFFER;
        subresource_data.pSysMem = mesh.indices.data();
        hr = device->CreateBuffer(&buffer_desc, &subresource_data, mesh.index_buffer.ReleaseAndGetAddressOf());

        _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

#if 1
        mesh.vertices.clear();
        mesh.indices.clear();
#endif

    }

   

    HRESULT hr = S_OK;
    D3D11_INPUT_ELEMENT_DESC input_element_desc[]{
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT},
        { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT},
        { "TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT},
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT},
        { "WEIGHTS", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT },
        { "BONES", 0, DXGI_FORMAT_R32G32B32A32_UINT, 0, D3D11_APPEND_ALIGNED_ELEMENT },
    };
    shader::create_vs_from_cso(device, "skinned_mesh_vs.cso", vertex_shader.ReleaseAndGetAddressOf(),
        input_layout.ReleaseAndGetAddressOf(), input_element_desc, ARRAYSIZE(input_element_desc));
    shader::create_ps_from_cso(device, "skinned_mesh_ps.cso", pixel_shader.ReleaseAndGetAddressOf());

    D3D11_BUFFER_DESC buffer_desc{};
    buffer_desc.ByteWidth = sizeof(constant);
    buffer_desc.Usage = D3D11_USAGE_DEFAULT;
    buffer_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    hr = device->CreateBuffer(&buffer_desc, nullptr, constant_buffer.ReleaseAndGetAddressOf());
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    for (std::unordered_map<uint64_t, material>::iterator iterator = materials.begin(); iterator != materials.end(); ++iterator) {
        for (size_t texture_index = 0; texture_index < 2; ++texture_index) {
            if (iterator->second.texture_filenames[texture_index].size() > 0) {
                std::filesystem::path path(fbx_filename);
                path.replace_filename(iterator->second.texture_filenames[texture_index]);
                D3D11_TEXTURE2D_DESC texture2d_desc;
                texture::load_texture_from_file(device, path.c_str(),
                    iterator->second.shader_resource_views[texture_index].GetAddressOf(), &texture2d_desc);
            }
            else {
                make_dummy_texture(device, iterator->second.shader_resource_views[texture_index].GetAddressOf(), texture_index == 1 ? 0xFFFF7F7F :  0xFFFFFF, 16);
            }
        }
       
    }

   

    if (materials.empty()) {
        material dummy_material;
        dummy_material.unique_id = 1;
        dummy_material.name = "dummy";
        dummy_material.Kd = DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);

        make_dummy_texture(device, dummy_material.shader_resource_views[0].GetAddressOf(), 0xFFFFFF, 16);
        materials.emplace(dummy_material.unique_id, std::move(dummy_material));
    }
}


skinned_mesh::skinned_mesh(ID3D11Device* device, const char* fbx_filename, bool triangulate) {
    std::filesystem::path cereal_filename(fbx_filename);
    cereal_filename.replace_extension("cereal");
    if (std::filesystem::exists(cereal_filename.c_str())) {
        std::ifstream ifs(cereal_filename.c_str(), std::ios::binary);
        cereal::BinaryInputArchive deserialization(ifs);
        deserialization(scene_view, meshes, materials, animation_clips);
    }
    else {
        FbxManager* fbx_manager{ FbxManager::Create() };
        FbxScene* fbx_scene{ FbxScene::Create(fbx_manager, "") };
        FbxImporter* fbx_importer{ FbxImporter::Create(fbx_manager, "") };
        bool import_status{ false };
        import_status = fbx_importer->Initialize(fbx_filename);
        _ASSERT_EXPR_A(import_status, fbx_importer->GetStatus().GetErrorString());

        import_status = fbx_importer->Import(fbx_scene);
        _ASSERT_EXPR_A(import_status, fbx_importer->GetStatus().GetErrorString());

        FbxGeometryConverter fbx_converter(fbx_manager);
        if (triangulate) {
            fbx_converter.Triangulate(fbx_scene, true, false);
            fbx_converter.RemoveBadPolygonsFromMeshes(fbx_scene);
        }

        std::function<void(FbxNode*)> traverse{ [&](FbxNode* fbx_node) {
            scene::node& node{ scene_view.nodes.emplace_back() };
            node.attribute = fbx_node->GetNodeAttribute() ?
                fbx_node->GetNodeAttribute()->GetAttributeType() : FbxNodeAttribute::EType::eUnknown;
            node.name = fbx_node->GetName();
            node.unique_id = fbx_node->GetUniqueID();
            node.parent_index = scene_view.indexof(fbx_node->GetParent() ? fbx_node->GetParent()->GetUniqueID() : 0);
            for (int child_index = 0; child_index < fbx_node->GetChildCount(); ++child_index) {
                traverse(fbx_node->GetChild(child_index));
            }
        } };
        traverse(fbx_scene->GetRootNode());

        fetch_meshes(fbx_scene, meshes);
        fetch_materials(fbx_scene, materials);
        fetch_animation(fbx_scene, animation_clips, 0);

        fbx_manager->Destroy();

        std::ofstream ofs(cereal_filename.c_str(), std::ios::binary);
        cereal::BinaryOutputArchive serialization(ofs);
        serialization(scene_view, meshes, materials, animation_clips);
    }
    create_com_objects(device, fbx_filename);
}

//void skinned_mesh::render(ID3D11DeviceContext* immediate_context, const DirectX::XMFLOAT4X4& world, const DirectX::XMFLOAT4& material_color, const animation::keyframe* keyframe) {
//    for (const mesh& mesh : meshes) {
//        uint32_t stride{ sizeof(vertex) }; 
//        uint32_t offset{ 0 }; 
//        immediate_context->IASetVertexBuffers(0, 1, mesh.vertex_buffer.GetAddressOf(), &stride, &offset); 
//        immediate_context->IASetIndexBuffer(mesh.index_buffer.Get(), DXGI_FORMAT_R32_UINT, 0); 
//        immediate_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); 
//        immediate_context->IASetInputLayout(input_layout.Get()); 
//
//        immediate_context->VSSetShader(vertex_shader.Get(), nullptr, 0); 
//        immediate_context->PSSetShader(pixel_shader.Get(), nullptr, 0); 
//        
//       /* const material& mat = materials.cbegin()->second; 
//        immediate_context->PSSetShaderResources(0, 1, materials.cbegin()->second.shader_resource_views[0].GetAddressOf());
//
//        DirectX::XMFLOAT4 combined_color; 
//        DirectX::XMStoreFloat4(&combined_color, DirectX::XMVectorMultiply(DirectX::XMLoadFloat4(&material_color), DirectX::XMLoadFloat4(&mat.Kd))); */
//        constant data; 
//        data.world = world; 
//
//        //XMStoreFloat4x4(&data.world, XMLoadFloat4x4(&mesh.defualt_global_transform) * XMLoadFloat4x4(&world));
//        const animation::keyframe::node& mesh_node{ keyframe->nodes.at(mesh.node_index) }; 
//        XMStoreFloat4x4(&data.world, XMLoadFloat4x4(&mesh_node.global_transform) * XMLoadFloat4x4(&world)); 
//
//       
//
//#if 1
//        XMMATRIX B[3];
//        B[0] = XMLoadFloat4x4(&mesh.bind_pose.bones.at(0).offset_transform);
//        B[1] = XMLoadFloat4x4(&mesh.bind_pose.bones.at(1).offset_transform);
//        B[2] = XMLoadFloat4x4(&mesh.bind_pose.bones.at(2).offset_transform);
//
//        XMMATRIX A[3];
//        A[0] = XMMatrixRotationRollPitchYaw(XMConvertToRadians(90), 0, 0);
//        A[1] = XMMatrixRotationRollPitchYaw(0, 0, XMConvertToRadians(45)) * XMMatrixTranslation(0, 2, 0);
//        A[2] = XMMatrixRotationRollPitchYaw(0, 0, XMConvertToRadians(-45)) * XMMatrixTranslation(0, 2, 0);
//
//        XMStoreFloat4x4(&data.bone_transforms[0], B[0] * A[0]);
//        XMStoreFloat4x4(&data.bone_transforms[1], B[1] * A[1] * A[0]);
//        XMStoreFloat4x4(&data.bone_transforms[2], B[2] * A[2] * A[1] * A[0]);
//#endif
//        const size_t bone_count{ mesh.bind_pose.bones.size() };
//        for (int bone_index = 0; bone_index < bone_count; ++bone_index) {
//            const skeleton::bone& bone{ mesh.bind_pose.bones.at(bone_index) };
//            const animation::keyframe::node& bone_node{ keyframe->nodes.at(bone.noded_index) };
//            XMStoreFloat4x4(&data.bone_transforms[bone_index],
//                XMLoadFloat4x4(&bone.offset_transform) * XMLoadFloat4x4(&bone_node.global_transform) *
//                XMMatrixInverse(nullptr, XMLoadFloat4x4(&mesh.defualt_global_transform))
//            );
//        }
//
//        for (const mesh::subset& subset : mesh.subsets) {
//            if (materials.count(subset.material_unique_id) > 0) {
//                const material& material = materials.at(subset.material_unique_id);
//                XMStoreFloat4(&data.material_color, XMLoadFloat4(&material_color) * XMLoadFloat4(&material.Kd));
//                
//                immediate_context->PSSetShaderResources(0, 1, material.shader_resource_views[0].GetAddressOf());
//            }
//            else {
//                // Default material handling: no texture, constant color
//                DirectX::XMFLOAT4 default_color(0.5f, 0.5f, 0.5f, 1.0f); // Gray color as a default
//                data.material_color = default_color;
//            }
//            immediate_context->UpdateSubresource(constant_buffer.Get(), 0, 0, &data, 0, 0); 
//            immediate_context->VSSetConstantBuffers(0, 1, constant_buffer.GetAddressOf()); 
//            //immediate_context->PSSetShaderResources(0, 1, material.shader_resource_views[0].GetAddressOf()); 
//            immediate_context->DrawIndexed(subset.index_count, subset.start_index_location, 0); 
//        }
//      /*  data.material_color = material_color; 
//        immediate_context->UpdateSubresource(constant_buffer.Get(), 0, 0, &data, 0, 0); 
//        immediate_context->VSSetConstantBuffers(0, 1, constant_buffer.GetAddressOf()); 
//
//        D3D11_BUFFER_DESC buffer_desc; 
//        mesh.index_buffer->GetDesc(&buffer_desc); 
//        immediate_context->DrawIndexed(buffer_desc.ByteWidth / sizeof(uint32_t), 0, 0); */
//    }
//}

void skinned_mesh::render(ID3D11DeviceContext* immediate_context, const DirectX::XMFLOAT4X4& world, const DirectX::XMFLOAT4& material_color, const animation::keyframe* keyframe) {
    for (const mesh& mesh : meshes) {
        uint32_t stride{ sizeof(vertex) };
        uint32_t offset{ 0 };
        immediate_context->IASetVertexBuffers(0, 1, mesh.vertex_buffer.GetAddressOf(), &stride, &offset);
        immediate_context->IASetIndexBuffer(mesh.index_buffer.Get(), DXGI_FORMAT_R32_UINT, 0);
        immediate_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        immediate_context->IASetInputLayout(input_layout.Get());

        immediate_context->VSSetShader(vertex_shader.Get(), nullptr, 0);
        immediate_context->PSSetShader(pixel_shader.Get(), nullptr, 0);

        constant data;
        if (keyframe && keyframe->nodes.size() > 0) {
            const animation::keyframe::node& mesh_node{ keyframe->nodes.at(mesh.node_index) };
            XMStoreFloat4x4(&data.world, XMLoadFloat4x4(&mesh_node.global_transform) * XMLoadFloat4x4(&world));

            const size_t bone_count{ mesh.bind_pose.bones.size() };
            _ASSERT_EXPR(bone_count < MAX_BONES, L"The value of the 'bone_count' has exceeded MAX_BONES.");

            for (size_t bone_index = 0; bone_index < bone_count; ++bone_index) {
                const skeleton::bone& bone{ mesh.bind_pose.bones.at(bone_index) };
                const animation::keyframe::node& bone_node{ keyframe->nodes.at(bone.noded_index) };
                XMStoreFloat4x4(&data.bone_transforms[bone_index],
                    XMLoadFloat4x4(&bone.offset_transform) * XMLoadFloat4x4(&bone_node.global_transform) *
                    XMMatrixInverse(nullptr, XMLoadFloat4x4(&mesh.defualt_global_transform))
                );
            }
        }
        else {
            XMStoreFloat4x4(&data.world,
                XMLoadFloat4x4(&mesh.defualt_global_transform) * XMLoadFloat4x4(&world));
            for (size_t bone_index = 0; bone_index < MAX_BONES; ++bone_index) {
                data.bone_transforms[bone_index] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
            }
        }

        for (const mesh::subset& subset : mesh.subsets) {
            if (materials.count(subset.material_unique_id) > 0) {
                const material& material = materials.at(subset.material_unique_id);
                XMStoreFloat4(&data.material_color, XMLoadFloat4(&material_color) * XMLoadFloat4(&material.Kd));

                immediate_context->PSSetShaderResources(0, 1, material.shader_resource_views[0].GetAddressOf());
                immediate_context->PSSetShaderResources(1, 1, material.shader_resource_views[1].GetAddressOf());
            }
            else {
                // Default material handling: no texture, constant color
                DirectX::XMFLOAT4 default_color(0.5f, 0.5f, 0.5f, 1.0f); // Gray color as a default
                data.material_color = default_color;
            }
            immediate_context->UpdateSubresource(constant_buffer.Get(), 0, 0, &data, 0, 0);
            immediate_context->VSSetConstantBuffers(0, 1, constant_buffer.GetAddressOf());
            immediate_context->DrawIndexed(subset.index_count, subset.start_index_location, 0);
        }
    }
}


HRESULT skinned_mesh::make_dummy_texture(ID3D11Device* device, ID3D11ShaderResourceView** shader_resource_view, DWORD value/*0xAABBGGRR*/, UINT dimension) {
    HRESULT hr{ S_OK };

    D3D11_TEXTURE2D_DESC texture2d_desc{};
    texture2d_desc.Width = dimension;
    texture2d_desc.Height = dimension;
    texture2d_desc.MipLevels = 1;
    texture2d_desc.ArraySize = 1;
    texture2d_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    texture2d_desc.SampleDesc.Count = 1;
    texture2d_desc.Usage = D3D11_USAGE_DEFAULT;
    texture2d_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    size_t texels = dimension * dimension;
    unique_ptr<DWORD[]> sysmem{ make_unique<DWORD[]>(texels) };
    for (size_t i = 0; i < texels; ++i) sysmem[i] = value;
    D3D11_SUBRESOURCE_DATA subresource_data{};
    subresource_data.pSysMem = sysmem.get();
    subresource_data.SysMemPitch = sizeof(DWORD) * dimension;

    ComPtr<ID3D11Texture2D> texture2d;
    hr = device->CreateTexture2D(&texture2d_desc, &subresource_data, &texture2d);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    D3D11_SHADER_RESOURCE_VIEW_DESC shader_resource_view_desc{};
    shader_resource_view_desc.Format = texture2d_desc.Format;
    shader_resource_view_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    shader_resource_view_desc.Texture2D.MipLevels = 1;
    hr = device->CreateShaderResourceView(texture2d.Get(), &shader_resource_view_desc, shader_resource_view);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    return hr;
}

void skinned_mesh::update_animation(animation::keyframe& keyframe) {
    size_t node_count{ keyframe.nodes.size() }; 
    for (size_t node_index = 0; node_index < node_count; ++node_index) {
        animation::keyframe::node& node{ keyframe.nodes.at(node_index) }; 
        XMMATRIX S{ XMMatrixScaling(node.scaling.x, node.scaling.y, node.scaling.z) }; 
        XMMATRIX R{ XMMatrixRotationQuaternion(XMLoadFloat4(&node.rotation)) }; 
        XMMATRIX T{ XMMatrixTranslation(node.translation.x, node.translation.y, node.translation.z) }; 

        int64_t parent_index{ scene_view.nodes.at(node_index).parent_index }; 
        XMMATRIX P{ parent_index < 0 ? XMMatrixIdentity() : XMLoadFloat4x4(&keyframe.nodes.at(parent_index).global_transform) }; 

        XMStoreFloat4x4(&node.global_transform, S * R * T * P); 
    }
}

bool skinned_mesh::append_animation(const char* animation_filename, float sampling_rate) {
        
    FbxManager* fbx_manager{ FbxManager::Create() }; 
    FbxScene* fbx_scene{ FbxScene::Create(fbx_manager, "") }; 
    FbxImporter* fbx_importer{ FbxImporter::Create(fbx_manager, "") }; 
    bool import_status{ false }; 
    import_status = fbx_importer->Initialize(animation_filename); 
    _ASSERT_EXPR_A(import_status, fbx_importer->GetStatus().GetErrorString()); 
    import_status = fbx_importer->Import(fbx_scene); 
    _ASSERT_EXPR_A(import_status, fbx_importer->GetStatus().GetErrorString()); 

    fetch_animation(fbx_scene, animation_clips, sampling_rate); 

    fbx_manager->Destroy(); 
    return true; 
}

void skinned_mesh::blendanimations(const animation::keyframe* keyframes[2], float factor, animation::keyframe& keyframe) {
    size_t node_count{ keyframes[0]->nodes.size() }; 
    keyframe.nodes.resize(node_count); 
    for (size_t node_index = 0; node_index < node_count; ++node_index) {
        XMVECTOR S[2]{
            XMLoadFloat3(&keyframes[0]->nodes.at(node_index).scaling),
            XMLoadFloat3(&keyframes[0]->nodes.at(node_index).scaling)
        }; 
        XMStoreFloat3(&keyframe.nodes.at(node_index).scaling, XMVectorLerp(S[0], S[1], factor)); 

        XMVECTOR R[2]{
            XMLoadFloat4(&keyframes[0]->nodes.at(node_index).rotation),
            XMLoadFloat4(&keyframes[1]->nodes.at(node_index).rotation)
        };
        XMStoreFloat4(&keyframe.nodes.at(node_index).rotation, XMQuaternionSlerp(R[0], R[1], factor)); 

        XMVECTOR T[2]{
            XMLoadFloat3(&keyframes[0]->nodes.at(node_index).translation),
            XMLoadFloat3(&keyframes[1]->nodes.at(node_index).translation)
        };
        XMStoreFloat3(&keyframe.nodes.at(node_index).translation, XMVectorLerp(T[0], T[1], factor)); 

    }
}