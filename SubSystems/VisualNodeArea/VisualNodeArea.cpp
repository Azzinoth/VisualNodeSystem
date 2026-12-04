#include "VisualNodeArea.h"
#include "../../VisualNodeSystem.h"
#include <algorithm>
using namespace VisNodeSys;

static bool IsNumericKey(const Json::String& Key)
{
	return !Key.empty() && Key.find_first_not_of("0123456789") == Json::String::npos;
}

// Json::Value returns keys in alphabetical order ("10" is before "2"), but elements have to be loaded in the order they were saved.
static void SortKeysInSavedOrder(std::vector<Json::String>& Keys)
{
	std::stable_sort(Keys.begin(), Keys.end(), [](const Json::String& First, const Json::String& Second) {
		const bool bFirstIsNumeric = IsNumericKey(First);
		const bool bSecondIsNumeric = IsNumericKey(Second);
		if (!bFirstIsNumeric || !bSecondIsNumeric)
			return bFirstIsNumeric && !bSecondIsNumeric;

		if (First.size() != Second.size())
			return First.size() < Second.size();

		return First < Second;
	});
}

NodeArea::NodeArea(const FEUUID& ID)
{
	this->ID = ID;
	if (IsNull(ID))
		this->ID = GenerateID();

	SetSize(ImVec2(256, 256));
}

NodeArea::~NodeArea()
{
	Clear();
}

FEUUID NodeArea::GetID() const
{
	return ID;
}

const std::string& NodeArea::GetName() const
{
	return Name;
}

void NodeArea::SetName(std::string NewValue)
{
	Name = NewValue;

	// This area could be owned by a SubAreaNode in another area.
	// If it is, we need to update its name as well.
	SubAreaNode* ParentSubAreaNode = NODE_SYSTEM.FindOwnerSubAreaNode(GetID());
	if (ParentSubAreaNode != nullptr)
		ParentSubAreaNode->SetNameInternal(NewValue);
}

ImVec2 NodeArea::GetSize() const
{
	return Size;
}

void NodeArea::SetSize(const ImVec2 NewValue)
{
	if (NewValue.x < 1 || NewValue.y < 1)
		return;

	Size = NewValue;
}

ImVec2 NodeArea::GetPosition() const
{
	return Position;
}

void NodeArea::SetPosition(const ImVec2 NewValue)
{
	if (NewValue.x < 0 || NewValue.y < 0)
		return;

	Position = NewValue;
}

void NodeArea::Update()
{
	if (!NODE_CORE.bIsInTestMode)
		InputUpdate();

	for (int i = 0; i < static_cast<int>(Nodes.size()); i++)
	{
		if (Nodes[i]->bShouldBeDestroyed)
		{
			Delete(Nodes[i]);
			i--;
			break;
		}
	}

	if (!NODE_CORE.bIsInTestMode)
		Render();
}

void NodeArea::SetMainContextMenuFunction(const std::function<void()>& Function)
{
	MainContextMenuFunction = Function;
}

void NodeArea::Clear()
{
	bClearing = true;

	for (int i = 0; i < static_cast<int>(GroupComments.size()); i++)
	{
		if (Delete(GroupComments[i]))
			i--;
	}
	GroupComments.clear();
	SelectedGroupComments.clear();

	std::vector<FEUUID> NodesIDsToDelete;
	for (size_t i = 0; i < Nodes.size(); i++)
		NodesIDsToDelete.push_back(Nodes[i]->GetID());

	for (size_t i = 0; i < NodesIDsToDelete.size(); i++)
	{
		Node* NodeToDelete = GetNodeByID(NodesIDsToDelete[i]);
		if (NodeToDelete != nullptr)
		{
			NodeToDelete->bCouldBeDestroyedByUser = true;
			if (NodeToDelete != nullptr)
				Delete(NodeToDelete);
		}
	}
	Nodes.clear();
	SelectedNodes.clear();
	SelectedRerouteNodes.clear();

#ifdef VISUAL_NODE_SYSTEM_BUILD_EXECUTION_FLOW_NODES
	ExecutionEntryNodeID = FEUUID();
#endif

	RenderOffset = ImVec2(0, 0);
	NodeAreaWindow = nullptr;
	
	SocketLookingForConnection = nullptr;
	SocketHovered = nullptr;

	MouseSelectRegionMin = ImVec2(FLT_MAX, FLT_MAX);
	MouseSelectRegionMax = ImVec2(FLT_MAX, FLT_MAX);

	bClearing = false;
}

void NodeArea::Reset()
{
	Clear();

	MainContextMenuFunction = nullptr;
	NodeEventsCallbacks.clear();
}

void NodeArea::AddNodeEventCallback(std::function<void(Node*, NODE_EVENT)> Function)
{
	if (Function != nullptr)
		NodeEventsCallbacks.push_back(Function);
}

void NodeArea::PropagateNodeEventsCallbacks(Node* Node, const NODE_EVENT EventToPropagate) const
{
	for (size_t i = 0; i < NodeEventsCallbacks.size(); i++)
	{
		if (NodeEventsCallbacks[i] != nullptr)
			NodeEventsCallbacks[i](Node, EventToPropagate);
	}
}

bool NodeArea::SaveToFile(std::string FilePath) const
{
	const std::string JsonFile = ToJson();
	std::ofstream SaveFile;

	SaveFile.open(FilePath);
	if (!SaveFile.is_open())
		return false;

	SaveFile << JsonFile;
	SaveFile.close();

	return SaveFile.good();
}

bool NodeArea::SaveNodesToFile(std::string FilePath, std::vector<Node*> Nodes)
{
	if (Nodes.empty())
		return false;

	std::ofstream SaveFile;
	SaveFile.open(FilePath);
	if (!SaveFile.is_open())
		return false;

	const NodeArea* NewNodeArea = NODE_SYSTEM.CreateNodeArea(Nodes, std::vector<GroupComment*>());
	SaveFile << NewNodeArea->ToJson();
	SaveFile.close();
	NODE_SYSTEM.DeleteNodeArea(NewNodeArea);

	return SaveFile.good();
}

std::string NodeArea::ToJson() const
{
	Json::StreamWriterBuilder Builder;
	// Tweak the builder settings for a more compact JSON output.
	Builder.settings_["indentation"] = "";
	Builder.settings_["commentStyle"] = "None";

	return Json::writeString(Builder, ToJsonObject());
}

Json::Value NodeArea::ToJsonObject() const
{
	Json::Value Root;

	Root["ID"] = ToString(GetID());
	Root["Name"] = GetName();

	Json::Value NodesData(Json::objectValue);
	for (size_t i = 0; i < Nodes.size(); i++)
	{
		NodesData[std::to_string(i)] = Nodes[i]->ToJson();
	}
#ifdef VISUAL_NODE_SYSTEM_BUILD_EXECUTION_FLOW_NODES
	NodesData["ExecutionEntryNodeID"] = ToString(ExecutionEntryNodeID);
#endif

	Root["Nodes"] = std::move(NodesData);

	Json::Value ConnectionsData(Json::objectValue);
	for (size_t i = 0; i < Connections.size(); i++)
	{
		Json::Value& ConnectionData = ConnectionsData[std::to_string(i)];
		ConnectionData["In"]["SocketID"] = ToString(Connections[i]->In->GetID());
		size_t SocketIndex = 0;
		for (size_t j = 0; j < Connections[i]->In->GetParent()->Input.size(); j++)
		{
			if (Connections[i]->In->GetParent()->Input[j]->GetID() == Connections[i]->In->GetID())
				SocketIndex = j;
		}
		ConnectionData["In"]["SocketIndex"] = static_cast<Json::UInt64>(SocketIndex);
		ConnectionData["In"]["NodeID"] = ToString(Connections[i]->In->GetParent()->GetID());

		ConnectionData["Out"]["SocketID"] = ToString(Connections[i]->Out->GetID());
		SocketIndex = 0;
		for (size_t j = 0; j < Connections[i]->Out->GetParent()->Output.size(); j++)
		{
			if (Connections[i]->Out->GetParent()->Output[j]->GetID() == Connections[i]->Out->GetID())
				SocketIndex = j;
		}
		ConnectionData["Out"]["SocketIndex"] = static_cast<Json::UInt64>(SocketIndex);
		ConnectionData["Out"]["NodeID"] = ToString(Connections[i]->Out->GetParent()->GetID());

		for (size_t j = 0; j < Connections[i]->RerouteNodes.size(); j++)
		{
			Json::Value& RerouteData = ConnectionData["RerouteConnections"][std::to_string(j)];
			RerouteData["RerouteID"] = ToString(Connections[i]->RerouteNodes[j]->ID);
			RerouteData["PositionX"] = Connections[i]->RerouteNodes[j]->Position.x;
			RerouteData["PositionY"] = Connections[i]->RerouteNodes[j]->Position.y;

			std::string BeginSocketID = "";
			if (Connections[i]->RerouteNodes[j]->BeginSocket)
				BeginSocketID = ToString(Connections[i]->RerouteNodes[j]->BeginSocket->GetID());
			RerouteData["BeginSocketID"] = BeginSocketID;

			std::string EndSocketID = "";
			if (Connections[i]->RerouteNodes[j]->EndSocket)
				EndSocketID = ToString(Connections[i]->RerouteNodes[j]->EndSocket->GetID());
			RerouteData["EndSocketID"] = EndSocketID;

			std::string BeginRerouteID = "";
			if (Connections[i]->RerouteNodes[j]->BeginReroute)
				BeginRerouteID = ToString(Connections[i]->RerouteNodes[j]->BeginReroute->ID);
			RerouteData["BeginRerouteID"] = BeginRerouteID;

			std::string EndRerouteID = "";
			if (Connections[i]->RerouteNodes[j]->EndReroute)
				EndRerouteID = ToString(Connections[i]->RerouteNodes[j]->EndReroute->ID);
			RerouteData["EndRerouteID"] = EndRerouteID;
		}
	}
	Root["Connections"] = std::move(ConnectionsData);

	Json::Value GroupCommentsData;
	for (size_t i = 0; i < GroupComments.size(); i++)
	{
		GroupCommentsData[std::to_string(i)] = GroupComments[i]->ToJson();
	}
	Root["GroupComments"] = std::move(GroupCommentsData);

	Root["RenderOffset"]["X"] = RenderOffset.x;
	Root["RenderOffset"]["Y"] = RenderOffset.y;

	return Root;
}

std::pair<int, int> NodeArea::FindOutOfOrderConnectionPair(Json::Value& Root, std::vector<Json::String>& ConnectionList, std::unordered_map<FEUUID, Node*>& LoadedNodes)
{
	for (size_t i = 0; i < ConnectionList.size(); i++)
	{
		const Json::Value& ConnectionData = Root["Connections"][ConnectionList[i]];

		FEUUID OutSocketID = FromStringLegacyCompatible(ConnectionData["Out"]["SocketID"].asCString());
		FEUUID OutNodeID = FromStringLegacyCompatible(ConnectionData["Out"]["NodeID"].asCString());

		Node* ConnectionOutNode = LoadedNodes[OutNodeID];

		// Check against subsequent connections in the list.
		for (size_t j = i + 1; j < ConnectionList.size(); j++)
		{
			const Json::Value& NextConnectionData = Root["Connections"][ConnectionList[j]];

			FEUUID NextInSocketID = FromStringLegacyCompatible(NextConnectionData["In"]["SocketID"].asCString());
			FEUUID NextInNodeID = FromStringLegacyCompatible(NextConnectionData["In"]["NodeID"].asCString());

			Node* NextConnectionInNode = LoadedNodes[NextInNodeID];

			// If the output node of the current connection is the same as
			// the input node of a connection appearing later, we have a dependency.
			if (ConnectionOutNode == NextConnectionInNode)
				return std::make_pair(static_cast<int>(i), static_cast<int>(j));
		}
	}

	return std::make_pair(-1, -1);
}

static bool AreSavedSocketsSameAs(const Json::Value& SavedSockets, const Node* ExistingNode, NodeSocket::SocketFlow ExistingSocketsFlow)
{
	const bool bInputSockets = ExistingSocketsFlow == NodeSocket::SocketFlow::Input;
	const size_t ExistingSocketCount = bInputSockets ? ExistingNode->GetInputSocketCount() : ExistingNode->GetOutputSocketCount();
	if (!SavedSockets.isNull() && !SavedSockets.isObject())
		return false;

	if (SavedSockets.size() != ExistingSocketCount)
		return false;

	for (size_t i = 0; i < ExistingSocketCount; i++)
	{
		const std::string Key = std::to_string(i);
		if (!SavedSockets.isMember(Key) || !SavedSockets[Key].isObject() || !SavedSockets[Key]["AllowedTypes"].isArray())
			return false;

		const Json::Value& SavedTypes = SavedSockets[Key]["AllowedTypes"];
		const std::vector<std::string>& ExistingTypes = ExistingNode->GetSocketByIndex(i, ExistingSocketsFlow)->GetAllowedTypes();
		if (SavedTypes.size() != ExistingTypes.size())
			return false;

		for (unsigned int j = 0; j < SavedTypes.size(); j++)
		{
			if (!SavedTypes[j].isString() || SavedTypes[j].asString() != ExistingTypes[j])
				return false;
		}
	}

	return true;
}

bool NodeArea::IsSavedDataMatchingMirrorPartners(const Json::Value& Root) const
{
	if (!Root.isObject() || !Root.isMember("Nodes") || !Root["Nodes"].isObject())
		return true;

	const SubAreaNode* OwnerSubAreaNode = NODE_SYSTEM.FindOwnerSubAreaNode(GetID());
	const Json::Value& SavedNodes = Root["Nodes"];
	const std::vector<Json::String> NodeKeys = SavedNodes.getMemberNames();
	for (size_t i = 0; i < NodeKeys.size(); i++)
	{
		const Json::Value& SavedNode = SavedNodes[NodeKeys[i]];
		if (!SavedNode.isObject() || !SavedNode.isMember("NodeType") || !SavedNode["NodeType"].isString())
			continue;

		const std::string NodeType = SavedNode["NodeType"].asString();
		if (NodeType == "SubAreaInputNode" && OwnerSubAreaNode != nullptr)
		{
			if (!AreSavedSocketsSameAs(SavedNode["Output"], OwnerSubAreaNode, NodeSocket::SocketFlow::Input))
				return false;
		}
		else if (NodeType == "SubAreaOutputNode" && OwnerSubAreaNode != nullptr)
		{
			if (!AreSavedSocketsSameAs(SavedNode["Input"], OwnerSubAreaNode, NodeSocket::SocketFlow::Output))
				return false;
		}
		else if (NodeType == "LinkNode" && SavedNode.isMember("ID") && SavedNode["ID"].isString())
		{
			// Only a link node that is in this area now has a partner that stays as it is.
			const LinkNode* ExistingLinkNode = dynamic_cast<LinkNode*>(GetNodeByID(FromStringLegacyCompatible(SavedNode["ID"].asString())));
			const Node* PartnerNode = ExistingLinkNode != nullptr ? ExistingLinkNode->GetPartnerNode() : nullptr;
			if (PartnerNode == nullptr)
				continue;

			if (!AreSavedSocketsSameAs(SavedNode["Input"], PartnerNode, NodeSocket::SocketFlow::Output) ||
				!AreSavedSocketsSameAs(SavedNode["Output"], PartnerNode, NodeSocket::SocketFlow::Input))
				return false;
		}
	}

	return true;
}

static bool IsNodeInSavedData(const Json::Value& SavedNodes, const Node* ExistingNode)
{
	if (ExistingNode == nullptr)
		return true;

	const std::vector<Json::String> NodeKeys = SavedNodes.getMemberNames();
	for (size_t i = 0; i < NodeKeys.size(); i++)
	{
		const Json::Value& SavedNode = SavedNodes[NodeKeys[i]];
		if (!SavedNode.isObject() || !SavedNode["NodeType"].isString() || !SavedNode["ID"].isString())
			continue;

		if (SavedNode["NodeType"].asString() == ExistingNode->GetType() && FromStringLegacyCompatible(SavedNode["ID"].asString()) == ExistingNode->GetID())
			return true;
	}

	return false;
}

bool NodeArea::ShouldProceedWithLoading(const Json::Value& Root) const
{
	if (!Root.isObject() || !Root.isMember("Nodes"))
		return false;

	// Default builds of earlier versions(before v0.4.1) saved an area without nodes as "Nodes":null.
	if (!Root["Nodes"].isNull() && !Root["Nodes"].isObject())
		return false;

	if (!Root["Connections"].isNull() && !Root["Connections"].isObject())
		return false;

	if (!Root["GroupComments"].isNull() && !Root["GroupComments"].isObject())
		return false;

	if (Root.isMember("ID") && Root["ID"].isString())
	{
		const FEUUID LoadedID = FromStringLegacyCompatible(Root["ID"].asCString());
		const NodeArea* AreaWithSameID = NODE_SYSTEM.GetNodeAreaByID(LoadedID);
		if (AreaWithSameID != nullptr && AreaWithSameID != this)
			return false;

		// A SubAreaNode that owns this area and link records of a linked area refer to the area by its ID.
		// Loading data with a different ID would break the ownership or the link, so we refuse to load it.
		const bool bReferredByID = NODE_SYSTEM.FindOwnerSubAreaNode(ID) != nullptr || !NODE_SYSTEM.GetLinkDataByAreaID(ID).empty();
		if (bReferredByID && !IsNull(LoadedID) && LoadedID != ID)
			return false;
	}

	// If the loaded data does not contain the input and output nodes of the SubAreaNode that owns this area,
	// that SubAreaNode would be left dangling, so we refuse to load it.
	const SubAreaNode* OwnerSubAreaNode = NODE_SYSTEM.FindOwnerSubAreaNode(ID);
	if (OwnerSubAreaNode != nullptr)
	{
		if (!IsNodeInSavedData(Root["Nodes"], OwnerSubAreaNode->GetSubAreaInputNode()) || !IsNodeInSavedData(Root["Nodes"], OwnerSubAreaNode->GetSubAreaOutputNode()))
			return false;
	}

	return IsSavedDataMatchingMirrorPartners(Root);
}

bool NodeArea::LoadFromJson(const std::string& JsonText)
{
	Json::Value Root;
	bool bParsed = false;
	if (JsonText.find("{") != std::string::npos && JsonText.find("}") != std::string::npos && JsonText.find(":") != std::string::npos)
	{
		JSONCPP_STRING Error;
		Json::CharReaderBuilder Builder;

		const std::unique_ptr<Json::CharReader> Reader(Builder.newCharReader());
		bParsed = Reader->parse(JsonText.c_str(), JsonText.c_str() + JsonText.size(), &Root, &Error);
	}

	if (!bParsed)
		return false;

	return LoadFromJsonObject(Root);
}

bool NodeArea::LoadFromJsonObject(Json::Value& Root)
{
	if (!ShouldProceedWithLoading(Root))
		return false;

	// Loading deletes link nodes of this area, their partners in linked areas are kept to be linked again after the load.
	const FEUUID AreaIDBeforeLoad = ID;
	const std::vector<NodeSystem::NodeAreaLinkRecord> LinkRecords = NODE_SYSTEM.ExtractLinkRecordsOfArea(AreaIDBeforeLoad);
	LoadFromJsonInternal(Root);
	NODE_SYSTEM.RestoreLinksOfReloadedArea(this, AreaIDBeforeLoad, LinkRecords);

	return true;
}

void NodeArea::LoadFromJsonInternal(Json::Value& Root)
{
	Clear();

	if (Root.isMember("ID") && Root["ID"].isString())
	{
		const FEUUID SavedID = FromStringLegacyCompatible(Root["ID"].asCString());
		if (!IsNull(SavedID))
			ID = SavedID;
	}

	// Compatibility check, older versions did not have Name field.
	if (Root.isMember("Name") && Root["Name"].isString())
		Name = Root["Name"].asCString();

	std::unordered_map<FEUUID, Node*> LoadedNodes;
	std::vector<Json::String> NodesList = Root["Nodes"].getMemberNames();
	SortKeysInSavedOrder(NodesList);
	for (size_t i = 0; i < NodesList.size(); i++)
	{
		const std::string& NodeKey = NodesList[i];
		if (!Root["Nodes"][NodeKey].isObject())
			continue;

		if (!Root["Nodes"][NodeKey].isMember("NodeType"))
			continue;

		if (!Root["Nodes"][NodeKey]["NodeType"].isString())
			continue;

		std::string NodeType = Root["Nodes"][NodeKey]["NodeType"].asCString();
		Node* NewNode = NODE_FACTORY.CreateNode(NodeType);
		if (NewNode == nullptr)
		{
			if (NodeType == "VisualNode")
			{
				NewNode = new Node();
			}
			else
			{
				continue;
			}
		}

		bool bResult = NewNode->FromJson(Root["Nodes"][NodeKey]);
		if (!bResult)
		{
			// FE_TO_DO: Implement a more robust user notification system (e.g., logging, UI warning).
			delete NewNode;
			NewNode = nullptr;
			continue;
		}

		if (NewNode != nullptr)
		{
			if (AddNode(NewNode))
			{
				LoadedNodes[NewNode->GetID()] = NewNode;
			}
			else
			{
				delete NewNode;
			}
		}
	}

#ifdef VISUAL_NODE_SYSTEM_BUILD_EXECUTION_FLOW_NODES
	if (Root["Nodes"].isMember("ExecutionEntryNodeID") && Root["Nodes"]["ExecutionEntryNodeID"].isString())
		SetExecutionEntryNodeByID(FromStringLegacyCompatible(Root["Nodes"]["ExecutionEntryNodeID"].asString()));
#endif

	if (Root.isMember("Connections") && !Root["Connections"].isNull())
	{
		std::vector<Json::String> ConnectionsList = Root["Connections"].getMemberNames();
		SortKeysInSavedOrder(ConnectionsList);
		std::vector<Json::String> ValidConnectionKeys;
		for (size_t i = 0; i < ConnectionsList.size(); i++)
		{
			if (!Root["Connections"][ConnectionsList[i]].isObject())
				continue;

			const Json::Value& ConnectionData = Root["Connections"][ConnectionsList[i]];
			if (!ConnectionData.isMember("In") || !ConnectionData.isMember("Out") || !ConnectionData["In"].isObject() || !ConnectionData["Out"].isObject())
				continue;

			// FE_TO_DO: Implement a more robust user notification system (e.g., logging, UI warning).
			if (!ConnectionData["In"].isMember("SocketID") || !ConnectionData["In"]["SocketID"].isString() ||
				!ConnectionData["In"].isMember("NodeID") || !ConnectionData["In"]["NodeID"].isString() ||
				!ConnectionData["Out"].isMember("SocketID") || !ConnectionData["Out"]["SocketID"].isString() ||
				!ConnectionData["Out"].isMember("NodeID") || !ConnectionData["Out"]["NodeID"].isString())
				continue;

			FEUUID InSocketID = FromStringLegacyCompatible(ConnectionData["In"]["SocketID"].asCString());
			FEUUID InNodeID = FromStringLegacyCompatible(ConnectionData["In"]["NodeID"].asCString());

			FEUUID OutSocketID = FromStringLegacyCompatible(ConnectionData["Out"]["SocketID"].asCString());
			FEUUID OutNodeID = FromStringLegacyCompatible(ConnectionData["Out"]["NodeID"].asCString());

			if (LoadedNodes.find(InNodeID) == LoadedNodes.end() || LoadedNodes.find(OutNodeID) == LoadedNodes.end())
				continue;

			ValidConnectionKeys.push_back(ConnectionsList[i]);
		}

		// Process connections.
		std::vector<Json::String> FailedConnectionsList;
		for (size_t i = 0; i < ValidConnectionKeys.size(); i++)
		{
			const Json::Value& ConnectionData = Root["Connections"][ValidConnectionKeys[i]];

			if (!WorkOnLoadedConnection(Root, ConnectionData, LoadedNodes))
				FailedConnectionsList.push_back(ValidConnectionKeys[i]);
		}

		if (!FailedConnectionsList.empty())
		{
			// Reorder failed connections for type resolution.
			// Required because multi-type socket outputs depend on connected inputs to determine their final type.
			// This loop enforces that inputs to a node are processed before its outputs, enabling type deduction.
			// It ensures this order via repeated swapping based on the detected dependency (e.g., process A->B before B->C).
			size_t MaxSwaps = FailedConnectionsList.size() * FailedConnectionsList.size();
			size_t SwapCount = 0;
			while (SwapCount < MaxSwaps)
			{
				std::pair<int, int> SwapIndices = FindOutOfOrderConnectionPair(Root, FailedConnectionsList, LoadedNodes);
				if (SwapIndices.first == -1 || SwapIndices.second == -1)
					break;

				std::string KeyToSwap = FailedConnectionsList[SwapIndices.first];
				FailedConnectionsList[SwapIndices.first] = FailedConnectionsList[SwapIndices.second];
				FailedConnectionsList[SwapIndices.second] = KeyToSwap;

				SwapCount++;
			}

			for (size_t i = 0; i < FailedConnectionsList.size(); i++)
			{
				const Json::Value& ConnectionData = Root["Connections"][FailedConnectionsList[i]];
				if (!WorkOnLoadedConnection(Root, ConnectionData, LoadedNodes))
					continue;
			}

			// Retried connections were added last, so the saved order has to be restored.
			RestoreSavedOrderOfConnections(Root["Connections"], ValidConnectionKeys);
		}
	}

	if (Root.isMember("GroupComments") && !Root["GroupComments"].isNull())
	{
		std::vector<Json::String> GroupCommentsList = Root["GroupComments"].getMemberNames();
		SortKeysInSavedOrder(GroupCommentsList);
		for (size_t i = 0; i < GroupCommentsList.size(); i++)
		{
			const std::string& GroupCommentKey = GroupCommentsList[i];
			if (!Root["GroupComments"][GroupCommentKey].isObject())
				continue;

			GroupComment* NewGroupComment = new GroupComment();
			if (!NewGroupComment->FromJson(Root["GroupComments"][GroupCommentKey]))
			{
				delete NewGroupComment;
				continue;
			}

			if (!AddGroupComment(NewGroupComment))
				delete NewGroupComment;
		}
	}

	if (Root.isMember("RenderOffset"))
	{
		const Json::Value& Offset = Root["RenderOffset"];
		if (Offset.isObject() && Offset.isMember("X") && Offset["X"].isNumeric()
							  && Offset.isMember("Y") && Offset["Y"].isNumeric())
		{
			SetRenderOffset(ImVec2(Offset["X"].asFloat(), Offset["Y"].asFloat()));
		}
	}
}

void NodeArea::RestoreSavedOrderOfConnections(const Json::Value& SavedConnections, const std::vector<Json::String>& KeysInSavedOrder)
{
	std::vector<Connection*> OrderedConnections;
	std::unordered_set<Connection*> AlreadyOrdered;
	for (size_t i = 0; i < KeysInSavedOrder.size(); i++)
	{
		const Json::Value& ConnectionData = SavedConnections[KeysInSavedOrder[i]];
		const NodeSocket* OutSocket = GetSocketByID(FromStringLegacyCompatible(ConnectionData["Out"]["NodeID"].asCString()), FromStringLegacyCompatible(ConnectionData["Out"]["SocketID"].asCString()));
		const NodeSocket* InSocket = GetSocketByID(FromStringLegacyCompatible(ConnectionData["In"]["NodeID"].asCString()), FromStringLegacyCompatible(ConnectionData["In"]["SocketID"].asCString()));
		if (OutSocket == nullptr || InSocket == nullptr)
			continue;

		Connection* LoadedConnection = GetConnection(OutSocket, InSocket);
		if (LoadedConnection != nullptr && AlreadyOrdered.insert(LoadedConnection).second)
			OrderedConnections.push_back(LoadedConnection);
	}

	// Connections that are not in the saved data, for example created by callbacks, go after the saved ones.
	for (size_t i = 0; i < Connections.size(); i++)
	{
		if (AlreadyOrdered.find(Connections[i]) == AlreadyOrdered.end())
			OrderedConnections.push_back(Connections[i]);
	}

	Connections = OrderedConnections;

	// Sockets list their connected sockets in the order the connections were created in.
	for (size_t i = 0; i < Connections.size(); i++)
	{
		Connections[i]->Out->ConnectedSockets.clear();
		Connections[i]->In->ConnectedSockets.clear();
	}

	for (size_t i = 0; i < Connections.size(); i++)
	{
		Connections[i]->Out->ConnectedSockets.push_back(Connections[i]->In);
		Connections[i]->In->ConnectedSockets.push_back(Connections[i]->Out);
	}
}

bool NodeArea::WorkOnLoadedConnection(Json::Value& Root, const Json::Value& ConnectionData, std::unordered_map<FEUUID, Node*>& LoadedNodes)
{
	FEUUID InSocketID = FromStringLegacyCompatible(ConnectionData["In"]["SocketID"].asCString());
	FEUUID InNodeID = FromStringLegacyCompatible(ConnectionData["In"]["NodeID"].asCString());

	FEUUID OutSocketID = FromStringLegacyCompatible(ConnectionData["Out"]["SocketID"].asCString());
	FEUUID OutNodeID = FromStringLegacyCompatible(ConnectionData["Out"]["NodeID"].asCString());

	if (!TryToConnect(LoadedNodes[OutNodeID], OutSocketID, LoadedNodes[InNodeID], InSocketID))
		return false;

	// AFTER_CONNECTED callbacks, inside TryToConnect, may have created or deleted connections.
	Connection* NewConnection = GetConnection(LoadedNodes[OutNodeID]->GetSocketByID(OutSocketID), LoadedNodes[InNodeID]->GetSocketByID(InSocketID));
	if (NewConnection == nullptr)
		return false;

	if (!ConnectionData.isMember("RerouteConnections"))
		return true;

	if (!ConnectionData["RerouteConnections"].isObject())
		return true;

	// First pass to fill information that does not depend on other reroutes.
	std::vector<Json::String> RerouteList = ConnectionData["RerouteConnections"].getMemberNames();
	std::unordered_map<size_t, RerouteNode*> JsonIndexToRerouteNode;
	for (size_t j = 0; j < RerouteList.size(); j++)
	{
		const Json::Value& CurrentReroute = ConnectionData["RerouteConnections"][std::to_string(j)];
		if (!CurrentReroute.isObject())
			continue;

		if (!CurrentReroute.isMember("RerouteID") || !CurrentReroute.isMember("PositionX") || !CurrentReroute.isMember("PositionY"))
			continue;

		if (!CurrentReroute["RerouteID"].isString() || !CurrentReroute["PositionX"].isNumeric() || !CurrentReroute["PositionY"].isNumeric())
			continue;

		RerouteNode* NewReroute = new RerouteNode();
		NewReroute->ID = FromStringLegacyCompatible(CurrentReroute["RerouteID"].asCString());
		if (IsNull(NewReroute->ID))
			NewReroute->ID = GenerateID();

		NewReroute->Parent = NewConnection;

		NewReroute->Position.x = CurrentReroute["PositionX"].asFloat();
		NewReroute->Position.y = CurrentReroute["PositionY"].asFloat();

		NewConnection->RerouteNodes.push_back(NewReroute);
		JsonIndexToRerouteNode[j] = NewReroute;
	}

	// Second pass to fill pointers. Only entries that survived the first pass have a RerouteNode to write to.
	for (size_t j = 0; j < RerouteList.size(); j++)
	{
		auto MappingIterator = JsonIndexToRerouteNode.find(j);
		if (MappingIterator == JsonIndexToRerouteNode.end())
			continue;

		RerouteNode* CurrentRerouteNode = MappingIterator->second;
		const Json::Value& CurrentReroute = ConnectionData["RerouteConnections"][std::to_string(j)];
		if (!CurrentReroute.isObject())
			continue;

		if (!CurrentReroute.isMember("BeginSocketID") || !CurrentReroute.isMember("EndSocketID") || !CurrentReroute.isMember("BeginRerouteID") || !CurrentReroute.isMember("EndRerouteID"))
			continue;

		if (!CurrentReroute["BeginSocketID"].isString() || !CurrentReroute["EndSocketID"].isString() || !CurrentReroute["BeginRerouteID"].isString() || !CurrentReroute["EndRerouteID"].isString())
			continue;

		FEUUID BeginSocketID = FromStringLegacyCompatible(CurrentReroute["BeginSocketID"].asCString());
		if (!IsNull(BeginSocketID))
		{
			NodeSocket* BeginSocket = NewConnection->Out;
			if (BeginSocketID == BeginSocket->GetID())
				CurrentRerouteNode->BeginSocket = BeginSocket;
		}

		FEUUID EndSocketID = FromStringLegacyCompatible(CurrentReroute["EndSocketID"].asCString());
		if (!IsNull(EndSocketID))
		{
			NodeSocket* EndSocket = NewConnection->In;
			if (EndSocketID == EndSocket->GetID())
				CurrentRerouteNode->EndSocket = EndSocket;
		}

		FEUUID BeginRerouteID = FromStringLegacyCompatible(CurrentReroute["BeginRerouteID"].asCString());
		if (!IsNull(BeginRerouteID))
		{
			RerouteNode* BeginReroute = nullptr;
			for (size_t k = 0; k < NewConnection->RerouteNodes.size(); k++)
			{
				if (BeginRerouteID == NewConnection->RerouteNodes[k]->ID)
					BeginReroute = NewConnection->RerouteNodes[k];
			}

			if (BeginReroute != nullptr)
				CurrentRerouteNode->BeginReroute = BeginReroute;
		}

		FEUUID EndRerouteID = FromStringLegacyCompatible(CurrentReroute["EndRerouteID"].asCString());
		if (!IsNull(EndRerouteID))
		{
			RerouteNode* EndReroute = nullptr;
			for (size_t k = 0; k < NewConnection->RerouteNodes.size(); k++)
			{
				if (EndRerouteID == NewConnection->RerouteNodes[k]->ID)
					EndReroute = NewConnection->RerouteNodes[k];
			}

			if (EndReroute != nullptr)
				CurrentRerouteNode->EndReroute = EndReroute;
		}
	}

	// If any of the reroute nodes are invalid, or they do not form a chain in the order they are stored in, we need to delete all of them.
	if (!IsRerouteChainValid(NewConnection))
	{
		for (size_t j = 0; j < NewConnection->RerouteNodes.size(); j++)
		{
			delete NewConnection->RerouteNodes[j];
			NewConnection->RerouteNodes.erase(NewConnection->RerouteNodes.begin() + j, NewConnection->RerouteNodes.begin() + j + 1);
			j--;
		}
	}

	return true;
}

bool NodeArea::LoadFromFile(std::string FilePath)
{
	std::ifstream NodesFile;
	NodesFile.open(FilePath);
	if (!NodesFile.is_open())
		return false;

	std::stringstream FileData;
	FileData << NodesFile.rdbuf();
	NodesFile.close();

	return LoadFromJson(FileData.str());
}

Node* NodeArea::GetNodeByID(const FEUUID& NodeID) const
{
	for (size_t i = 0; i < Nodes.size(); i++)
	{
		if (Nodes[i]->GetID() == NodeID)
			return Nodes[i];
	}

	return nullptr;
}

std::vector<Node*> NodeArea::GetNodesByName(const std::string NodeName) const
{
	std::vector<Node*> Result;
	for (size_t i = 0; i < Nodes.size(); i++)
	{
		if (Nodes[i]->GetName() == NodeName)
			Result.push_back(Nodes[i]);
	}

	return Result;
}

std::vector<Node*> NodeArea::GetNodesByStringType(const std::string NodeType) const
{
	std::vector<Node*> Result;
	for (size_t i = 0; i < Nodes.size(); i++)
	{
		if (Nodes[i]->GetType() == NodeType)
			Result.push_back(Nodes[i]);
	}

	return Result;
}

size_t NodeArea::GetNodeCount() const
{
	return Nodes.size();
}

bool NodeArea::IsEmptyOrFilledByNulls(const std::vector<Node*> Vector)
{
	for (size_t i = 0; i < Vector.size(); i++)
	{
		if (Vector[i] != nullptr)
			return false;
	}

	return true;
}

ConnectionStyle* NodeArea::GetConnectionStyle(const NodeSocket* ParticipantOfConnection) const
{
	if (ParticipantOfConnection == nullptr)
		return nullptr;

	for (size_t i = 0; i < Connections.size(); i++)
	{
		if (Connections[i]->In == ParticipantOfConnection || Connections[i]->Out == ParticipantOfConnection)
			return &Connections[i]->Style;
	}

	return nullptr;
}

std::vector<ConnectionSegment> NodeArea::GetConnectionSegments(const Connection* Connection) const
{
	std::vector<ConnectionSegment> Result;
	ConnectionSegment CurrentSegment;
	
	ImVec2 BeginPosition;
	ImVec2 EndPosition;

	if (Connection->RerouteNodes.empty())
	{
		BeginPosition = SocketToPosition(Connection->Out);
		EndPosition = SocketToPosition(Connection->In);

		CurrentSegment.Begin = BeginPosition;
		CurrentSegment.BeginSocket = Connection->Out;
		CurrentSegment.End = EndPosition;
		CurrentSegment.EndSocket = Connection->In;
		Result.push_back(CurrentSegment);
	}
	else
	{
		for (size_t i = 0; i < Connection->RerouteNodes.size(); i++)
		{	
			// First we will add segment from start to current reroute
			if (Connection->RerouteNodes[i]->BeginSocket != nullptr)
			{
				BeginPosition = SocketToPosition(Connection->RerouteNodes[i]->BeginSocket);
				CurrentSegment.BeginSocket = Connection->RerouteNodes[i]->BeginSocket;
			}
			else
			{
				BeginPosition = LocalToScreen(Connection->RerouteNodes[i]->BeginReroute->Position);
				CurrentSegment.BeginReroute = Connection->RerouteNodes[i]->BeginReroute;
			}
			
			EndPosition = LocalToScreen(Connection->RerouteNodes[i]->Position);
			CurrentSegment.EndReroute = Connection->RerouteNodes[i];

			CurrentSegment.Begin = BeginPosition;
			CurrentSegment.End = EndPosition;
			Result.push_back(CurrentSegment);

			// Then we will add segment from current reroute to end, only if it is last reroute
			if (i == Connection->RerouteNodes.size() - 1)
			{
				CurrentSegment = ConnectionSegment();
				BeginPosition = LocalToScreen(Connection->RerouteNodes[i]->Position);
				CurrentSegment.BeginReroute = Connection->RerouteNodes[i];

				EndPosition = SocketToPosition(Connection->RerouteNodes[i]->EndSocket);
				CurrentSegment.EndSocket = Connection->RerouteNodes[i]->EndSocket;

				CurrentSegment.Begin = BeginPosition;
				CurrentSegment.End = EndPosition;
				Result.push_back(CurrentSegment);
			}
		}
	}

	return Result;
}

ImVec2 NodeArea::LocalToScreen(ImVec2 LocalPosition) const
{
	ImVec2 WindowPosition = ImVec2(0.0f, 0.0f);
	if (GetCurrentWindowImpl() != nullptr)
		WindowPosition = GetCurrentWindowImpl()->Pos;

	return WindowPosition + LocalPosition * Zoom + RenderOffset;
}

ImVec2 NodeArea::ScreenToLocal(ImVec2 ScreenPosition) const
{
	ImVec2 WindowPosition = ImVec2(0.0f, 0.0f);
	if (GetCurrentWindowImpl() != nullptr)
		WindowPosition = GetCurrentWindowImpl()->Pos;

	return (ScreenPosition - WindowPosition - RenderOffset) / Zoom;
}

std::vector<ImVec2> NodeArea::GetTangentsForLine(const ImVec2 Begin, const ImVec2 End) const
{
	std::vector<ImVec2> Result;
	Result.resize(2);

	float ScaledXTangentMagnitude = Settings.Style.GeneralConnection.LineXTangentMagnitude * Zoom;
	float ScaledYTangentMagnitude = Settings.Style.GeneralConnection.LineYTangentMagnitude * Zoom;

	Result[0] = ImVec2(ScaledXTangentMagnitude, ScaledYTangentMagnitude);
	Result[1] = ImVec2(ScaledXTangentMagnitude, ScaledYTangentMagnitude);

	if (Begin.x >= End.x && Begin.y >= End.y)
	{
		Result[0] = ImVec2(-ScaledXTangentMagnitude, ScaledYTangentMagnitude);
		Result[1] = ImVec2(-ScaledXTangentMagnitude, ScaledYTangentMagnitude);
	}

	return Result;
}

bool NodeArea::IsRectsOverlapping(ImVec2 FirstRectMin, ImVec2 FirstRectSize, ImVec2 SecondRectMin, ImVec2 SecondRectSize)
{
	if (FirstRectMin.x < (SecondRectMin.x + SecondRectSize.x) &&
		(FirstRectMin.x + FirstRectSize.x) > SecondRectMin.x &&
		FirstRectMin.y < (SecondRectMin.y + SecondRectSize.y) &&
		(FirstRectMin.y + FirstRectSize.y) > SecondRectMin.y)
	{
		return true;
	}

	return false;
}

bool NodeArea::IsSecondRectInsideFirstOne(ImVec2 FirstRectMin, ImVec2 FirstRectSize, ImVec2 SecondRectMin, ImVec2 SecondRectSize) const
{
	if (SecondRectMin.x >= FirstRectMin.x &&
	   (SecondRectMin.x + SecondRectSize.x) <= (FirstRectMin.x + FirstRectSize.x) &&
	   SecondRectMin.y >= FirstRectMin.y &&
	   (SecondRectMin.y + SecondRectSize.y) <= (FirstRectMin.y + FirstRectSize.y))
	{
		return true;
	}

	return false;
}

ImGuiWindow* NodeArea::GetCurrentWindowImpl() const
{
	ImGuiContext* Context = ImGui::GetCurrentContext();
	if (Context == nullptr)
		return nullptr;

	return Context->CurrentWindow;
}

#ifdef VISUAL_NODE_SYSTEM_BUILD_EXECUTION_FLOW_NODES
Node* NodeArea::GetExecutionEntryNode() const
{
	return GetNodeByID(ExecutionEntryNodeID);
}

bool NodeArea::SetExecutionEntryNode(Node* TargetNode)
{
	if (TargetNode == nullptr)
		return false;

	return SetExecutionEntryNodeByID(TargetNode->GetID());
}

bool NodeArea::SetExecutionEntryNodeByID(const FEUUID& NewEntryNodeID)
{
	if (IsNull(NewEntryNodeID))
		return false;

	Node* EntryNode = GetNodeByID(NewEntryNodeID);
	if (EntryNode == nullptr)
		return false;

	// Such node should have at least one output socket of type "EXECUTE".
	bool bAppropriateSocketFound = false;
	for (size_t i = 0; i < EntryNode->Output.size(); i++)
	{
		std::vector<std::string> AllowedTypes = EntryNode->Output[i]->GetAllowedTypes();
		for (size_t j = 0; j < AllowedTypes.size(); j++)
		{
			if (AllowedTypes[j] == "EXECUTE")
			{
				bAppropriateSocketFound = true;
				break;
			}
		}
	}

	if (!bAppropriateSocketFound)
		return false;

	ExecutionEntryNodeID = EntryNode->GetID();
	return true;
}

bool NodeArea::ExecuteNodeNetwork()
{
	// Clear this area and every area reachable from it through sub-area ownership and link connections.
	std::vector<NodeArea*> ToVisit = { this };
	std::vector<NodeArea*> Visited;
	for (size_t i = 0; i < ToVisit.size(); i++)
	{
		NodeArea* CurrentArea = ToVisit[i];
		if (CurrentArea == nullptr || NODE_SYSTEM.IsInAListOfAreas(CurrentArea, Visited))
			continue;

		Visited.push_back(CurrentArea);
		CurrentArea->LastExecutedNodes.clear();

		std::vector<NodeArea*> Children = CurrentArea->GetImediateChildren();
		ToVisit.insert(ToVisit.end(), Children.begin(), Children.end());

		std::vector<NodeArea*> DownstreamAreas = NODE_SYSTEM.GetImmediateDownstreamAreas(CurrentArea->GetID());
		ToVisit.insert(ToVisit.end(), DownstreamAreas.begin(), DownstreamAreas.end());
	}

	Node* EntryNode = GetExecutionEntryNode();
	if (EntryNode == nullptr)
		return false;

	TriggerOrphanSocketEvent(EntryNode, EXECUTE);

	// Execution that came close to the end of the stack was stopped before it finished.
	return !NODE_SYSTEM.bExecutionStoppedByStackLimit;
}

std::vector<Node*> NodeArea::GetLastExecutedNodes() const
{
	return LastExecutedNodes;
}

bool NodeArea::IsSaveExecutedNodes() const
{
	return Settings.bSaveExecutedNodes;
}

void NodeArea::SetSaveExecutedNodes(bool NewValue)
{
	Settings.bSaveExecutedNodes = NewValue;
}
#endif