// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "PCGGraphAuthoringLibrary.h"

#include "Engine/StaticMesh.h"
#include "PCGGraph.h"
#include "StructUtils/PropertyBag.h"

void UPCGGraphAuthoringLibrary::RefreshGraphEditor(UPCGGraph* Graph)
{
    if (IsValid(Graph))
    {
        Graph->OnGraphChangedDelegate.Broadcast(Graph, EPCGChangeType::ExternalModification);
    }
}

bool UPCGGraphAuthoringLibrary::AddVolumeScatterParameters(UPCGGraph* Graph)
{
    if (!IsValid(Graph))
    {
        return false;
    }

    Graph->Modify();
    FPropertyBagPropertyDesc Meshes(TEXT("Meshes"), EPropertyBagPropertyType::SoftObject, UStaticMesh::StaticClass());
    Meshes.ContainerTypes.Add(EPropertyBagContainerType::Array);
    FPropertyBagPropertyDesc VoxelSize(TEXT("VoxelSize"), EPropertyBagPropertyType::Struct);
    VoxelSize.MetaData.Emplace(TEXT("ToolTip"), TEXT("Voxel size of the generated grid."));
    FPropertyBagPropertyDesc RandomYaw(TEXT("RandomYaw"), EPropertyBagPropertyType::Bool);
    RandomYaw.MetaData.Emplace(TEXT("ToolTip"), TEXT("Randomize yaw per instance. Otherwise use the owning PCG actor's rotation."));

    if (Graph->AddUserParameters({ Meshes, VoxelSize, RandomYaw }) != EPropertyBagAlterationResult::Success)
    {
        return false;
    }
    Graph->SetGraphParameter(TEXT("VoxelSize"), FVector(400, 400, 200));
    Graph->SetGraphParameter(TEXT("RandomYaw"), true);
    return true;
}
