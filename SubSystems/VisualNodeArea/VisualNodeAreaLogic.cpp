#include "VisualNodeArea.h"
#include "../VisualNodeSystem.h"
using namespace VisNodeSys;

bool NodeArea::AddNode(Node* NewNode)
{
	if (NewNode == nullptr)
		return false;

	if (NewNode->GetParentArea() != nullptr)
		return false;

	if (GetNodeByID(NewNode->GetID()) != nullptr)
		return false;

	if (NewNode->GetType() == "LinkNode")
	{
		LinkNode* ReferenceNode = static_cast<LinkNode*>(NewNode);
		if (ReferenceNode->GetLinkedArea() == this)
			return false;
	}

	// A SubAreaNode cannot own the area it lives in.
	if (NewNode->GetType() == "SubAreaNode")
	{
		SubAreaNode* AsSubArea = static_cast<SubAreaNode*>(NewNode);
		if (AsSubArea->OwnedAreaID == GetID())
		{
			// Clear the OwnedAreaID before rejecting.
			AsSubArea->OwnedAreaID = FEUUID();
			return false;
		}

		// A SubAreaNode without an owned area considered broken, and we should not allow adding it to the area.
		if (IsNull(AsSubArea->OwnedAreaID))
			return false;
	}

	// if OwnerSubAreaNodeID of SubAreaInputNode resolves to a SubAreaNode whose GetOwnedArea() is not this, the field must be cleared.
	if (NewNode->GetType() == "SubAreaInputNode")
	{
		SubAreaInputNode* AsSubAreaInput = static_cast<SubAreaInputNode*>(NewNode);
		if (!IsNull(AsSubAreaInput->OwnerSubAreaNodeID))
		{
			Node* OwnerNode = NODE_SYSTEM.GetNodeByID(AsSubAreaInput->OwnerSubAreaNodeID);
			if (OwnerNode != nullptr && OwnerNode->GetType() == "SubAreaNode")
			{
				SubAreaNode* OwnerSubArea = static_cast<SubAreaNode*>(OwnerNode);
				if (OwnerSubArea->GetOwnedArea() != this)
					AsSubAreaInput->OwnerSubAreaNodeID = FEUUID();
			}
		}
	}

	// if OwnerSubAreaNodeID of SubAreaOutputNode resolves to a SubAreaNode whose GetOwnedArea() is not this, the field must be cleared.
	if (NewNode->GetType() == "SubAreaOutputNode")
	{
		SubAreaOutputNode* AsSubAreaOutput = static_cast<SubAreaOutputNode*>(NewNode);
		if (!IsNull(AsSubAreaOutput->OwnerSubAreaNodeID))
		{
			Node* OwnerNode = NODE_SYSTEM.GetNodeByID(AsSubAreaOutput->OwnerSubAreaNodeID);
			if (OwnerNode != nullptr && OwnerNode->GetType() == "SubAreaNode")
			{
				SubAreaNode* OwnerSubArea = static_cast<SubAreaNode*>(OwnerNode);
				if (OwnerSubArea->GetOwnedArea() != this)
					AsSubAreaOutput->OwnerSubAreaNodeID = FEUUID();
			}
		}
	}

	NewNode->ParentArea = this;
	Nodes.push_back(NewNode);

	return true;
}

std::vector<Connection*> NodeArea::GetAllConnections(const NodeSocket* Socket) const
{
	std::vector<Connection*> Result;

	for (size_t i = 0; i < Connections.size(); i++)
	{
		if (Connections[i]->In == Socket || Connections[i]->Out == Socket)
			Result.push_back(Connections[i]);
	}

	return Result;
}

std::vector<Connection*> NodeArea::GetAllConnections(const Node* Node) const
{
	std::vector<Connection*> Result;
	if (Node == nullptr)
		return Result;

	for (size_t i = 0; i < Connections.size(); i++)
	{
		if (Connections[i] == nullptr)
			continue;

		bool bTouchesNode = false;
		if (Connections[i]->In != nullptr && Connections[i]->In->GetParent() == Node)
			bTouchesNode = true;

		else if (Connections[i]->Out != nullptr && Connections[i]->Out->GetParent() == Node)
			bTouchesNode = true;

		if (bTouchesNode)
			Result.push_back(Connections[i]);
	}

	return Result;
}

Connection* NodeArea::GetConnection(const NodeSocket* FirstSocket, const NodeSocket* SecondSocket) const
{
	for (size_t i = 0; i < Connections.size(); i++)
	{
		if ((Connections[i]->In == FirstSocket && Connections[i]->Out == SecondSocket) || (Connections[i]->In == SecondSocket && Connections[i]->Out == FirstSocket))
			return Connections[i];
	}

	return nullptr;
}

NodeSocket* NodeArea::GetSocketByID(const FEUUID& NodeID, const FEUUID& SocketID) const
{
	Node* ParentNode = GetNodeByID(NodeID);
	return ParentNode != nullptr ? ParentNode->GetSocketByID(SocketID) : nullptr;
}

bool NodeArea::Delete(Connection* Connection)
{
	if (Connection == nullptr)
		return false;

	bool bOwnedByThis = false;
	for (size_t i = 0; i < Connections.size(); i++)
	{
		if (Connections[i] == Connection)
		{
			bOwnedByThis = true;
			break;
		}
	}

	if (!bOwnedByThis)
		return false;

	if (HoveredConnection == Connection)
		HoveredConnection = nullptr;

	UnSelect(Connection);

	for (size_t i = 0; i < Connection->RerouteNodes.size(); i++)
	{
		if (DeleteRerouteNodeByID(Connection->RerouteNodes[i]->GetID()))
			i--;
	}

	// Callbacks may delete the nodes, so they are stored as IDs and resolved before each use.
	std::vector<FEUUID> NodesToNotifyIDs;
	for (int i = 0; i < static_cast<int>(Connection->In->ConnectedSockets.size()); i++)
	{
		if (Connection->In->ConnectedSockets[i] == Connection->Out)
			NodesToNotifyIDs.push_back(Connection->In->ConnectedSockets[i]->Parent->GetID());
	}

	for (int i = 0; i < static_cast<int>(Connection->Out->ConnectedSockets.size()); i++)
	{
		if (Connection->Out->ConnectedSockets[i] == Connection->In)
			NodesToNotifyIDs.push_back(Connection->Out->ConnectedSockets[i]->Parent->GetID());
	}

	if (!bClearing)
	{
		for (size_t i = 0; i < NodesToNotifyIDs.size(); i++)
		{
			Node* NodeToNotify = GetNodeByID(NodesToNotifyIDs[i]);
			if (NodeToNotify != nullptr)
				PropagateNodeEventsCallbacks(NodeToNotify, BEFORE_DISCONNECTED);
		}

		// A BEFORE_DISCONNECTED callback may have caused the connection to be deleted already.
		bool bConnectionStillAlive = false;
		for (size_t i = 0; i < Connections.size(); i++)
		{
			if (Connections[i] == Connection)
			{
				bConnectionStillAlive = true;
				break;
			}
		}

		if (!bConnectionStillAlive)
			return true;
	}

	// SocketEvent of a node may delete its socket or the node itself,
	// so the connection is removed before the nodes are told and both sockets are found by IDs before each use.
	const FEUUID InNodeID = Connection->In->Parent->GetID();
	const FEUUID InSocketID = Connection->In->GetID();
	const FEUUID OutNodeID = Connection->Out->Parent->GetID();
	const FEUUID OutSocketID = Connection->Out->GetID();

	bool bShouldNotifyInNode = false;
	for (int i = 0; i < static_cast<int>(Connection->In->ConnectedSockets.size()); i++)
	{
		if (Connection->In->ConnectedSockets[i] == Connection->Out)
		{
			Connection->In->ConnectedSockets.erase(Connection->In->ConnectedSockets.begin() + i, Connection->In->ConnectedSockets.begin() + i + 1);
			bShouldNotifyInNode = true;
			i--;
		}
	}

	bool bShouldNotifyOutNode = false;
	for (int i = 0; i < static_cast<int>(Connection->Out->ConnectedSockets.size()); i++)
	{
		if (Connection->Out->ConnectedSockets[i] == Connection->In)
		{
			Connection->Out->ConnectedSockets.erase(Connection->Out->ConnectedSockets.begin() + i, Connection->Out->ConnectedSockets.begin() + i + 1);
			bShouldNotifyOutNode = true;
			i--;
		}
	}

	for (size_t i = 0; i < Connections.size(); i++)
	{
		if (Connections[i] == Connection)
		{
			delete Connection;
			Connections.erase(Connections.begin() + i, Connections.begin() + i + 1);
			break;
		}
	}

	// A node is told only while sockets of both ends exist.
	const NODE_SOCKET_EVENT EventType = bClearing ? DESTRUCTION : DISCONNECTED;
	if (bShouldNotifyInNode)
	{
		NodeSocket* InSocket = GetSocketByID(InNodeID, InSocketID);
		NodeSocket* OutSocket = GetSocketByID(OutNodeID, OutSocketID);
		// FE_TO_DO : Add some variation of disconnected event, like DISCONNECTED_INCOMING
		if (InSocket != nullptr && OutSocket != nullptr)
			InSocket->Parent->SocketEvent(InSocket, OutSocket, EventType);
	}

	if (bShouldNotifyOutNode)
	{
		NodeSocket* InSocket = GetSocketByID(InNodeID, InSocketID);
		NodeSocket* OutSocket = GetSocketByID(OutNodeID, OutSocketID);
		// FE_TO_DO : Add some variation of disconnected event, like DISCONNECTED_OUTGOING
		if (InSocket != nullptr && OutSocket != nullptr)
			OutSocket->Parent->SocketEvent(OutSocket, InSocket, EventType);
	}

	if (!bClearing)
	{
		for (size_t i = 0; i < NodesToNotifyIDs.size(); i++)
		{
			Node* NodeToNotify = GetNodeByID(NodesToNotifyIDs[i]);
			if (NodeToNotify != nullptr)
				PropagateNodeEventsCallbacks(NodeToNotify, AFTER_DISCONNECTED);
		}
	}

	return true;
}

bool NodeArea::DeleteRerouteNodeByID(const FEUUID& RerouteNodeID)
{
	Connection* OwnerConnection = nullptr;
	RerouteNode* RerouteNode = nullptr;
	size_t IndexOfRerouteNode = 0;
	for (size_t i = 0; i < Connections.size() && RerouteNode == nullptr; i++)
	{
		for (size_t j = 0; j < Connections[i]->RerouteNodes.size(); j++)
		{
			if (Connections[i]->RerouteNodes[j]->GetID() == RerouteNodeID)
			{
				OwnerConnection = Connections[i];
				RerouteNode = Connections[i]->RerouteNodes[j];
				IndexOfRerouteNode = j;
				break;
			}
		}
	}

	if (RerouteNode == nullptr)
		return false;

	if (RerouteNodeHovered == RerouteNode)
		RerouteNodeHovered = nullptr;

	UnSelect(RerouteNode);

	Connection* Connection = OwnerConnection;
	if (Connection->RerouteNodes.size() > 1)
	{
		// If the reroute node is the first one, we need to update the begin socket of the next one
		if (Connection->RerouteNodes[0] == RerouteNode)
		{
			Connection->RerouteNodes[1]->BeginSocket = Connection->RerouteNodes[0]->BeginSocket;
			Connection->RerouteNodes[1]->BeginReroute = nullptr;
		}
		// If the reroute node is the last one, we need to update the end socket of the previous one
		else if (Connection->RerouteNodes.back() == RerouteNode)
		{
			Connection->RerouteNodes[IndexOfRerouteNode - 1]->EndSocket = Connection->RerouteNodes[IndexOfRerouteNode]->EndSocket;
			Connection->RerouteNodes[IndexOfRerouteNode - 1]->EndReroute = nullptr;
		}
		// If the reroute node is in the middle, we need to update the previous and next one
		else
		{
			Connection->RerouteNodes[IndexOfRerouteNode - 1]->EndReroute = Connection->RerouteNodes[IndexOfRerouteNode + 1];
			Connection->RerouteNodes[IndexOfRerouteNode - 1]->EndSocket = nullptr;

			Connection->RerouteNodes[IndexOfRerouteNode + 1]->BeginReroute = Connection->RerouteNodes[IndexOfRerouteNode - 1];
			Connection->RerouteNodes[IndexOfRerouteNode + 1]->BeginSocket = nullptr;
		}
	}

	if (!Connection->RerouteNodes.empty())
	{
		delete RerouteNode;
		Connection->RerouteNodes.erase(Connection->RerouteNodes.begin() + IndexOfRerouteNode, Connection->RerouteNodes.begin() + IndexOfRerouteNode + 1);
		return true;
	}

	return false;
}

int NodeArea::GetNodeIndex(const Node* Node) const
{
	for (size_t i = 0; i < Nodes.size(); i++)
	{
		if (Nodes[i] == Node)
			return static_cast<int>(i);
	}

	return -1;
}

bool NodeArea::DeleteAllConnections(const Node* Node)
{
	while (true)
	{
		// Checked on each pass, a callback of the previous disconnection may delete the node.
		if (GetNodeIndex(Node) == -1)
			return false;

		std::vector<Connection*> NodeConnections = GetAllConnections(Node);
		if (NodeConnections.empty())
			return true;

		Delete(NodeConnections[0]);
	}
}

bool NodeArea::Delete(const Node* NodeToDelete)
{
	if (NodeToDelete == nullptr)
		return false;

	int Index = GetNodeIndex(NodeToDelete);
	if (Index == -1)
		return false;

	if (!NodeToDelete->bCouldBeDestroyedByUser)
		return false;

	UnSelect(NodeToDelete);

	// Capture the ID before firing DESTROYED callback.
	const FEUUID NodeToDeleteID = NodeToDelete->GetID();
	PropagateNodeEventsCallbacks(Nodes[Index], DESTROYED);

	// After propagating the DESTROYED event, the node might be already deleted.
	Node* CheckNode = GetNodeByID(NodeToDeleteID);
	if (CheckNode == nullptr)
		return false;

	// A BEFORE/AFTER_DISCONNECTED callback may re-enter Delete and free this node.
	if (!DeleteAllConnections(CheckNode))
		return true;

	NODE_SYSTEM.OnNodeDeletion(CheckNode);
	Node* NodeAfterOnNodeDeletion = GetNodeByID(NodeToDeleteID);
	// NODE_SYSTEM.OnNodeDeletion can potentially delete the node, so we need to check if it still exists before trying to delete it.
	if (NodeAfterOnNodeDeletion != nullptr)
	{
		int NewIndex = GetNodeIndex(NodeAfterOnNodeDeletion);
		DeleteNodeInternal(NodeAfterOnNodeDeletion, NewIndex);
	}

	return true;
}

void NodeArea::DeleteNodeInternal(const Node* Node, int Index)
{
	if (Node == nullptr)
		return;

	if (!Node->bCouldBeDestroyedByUser)
		return;

	if (Index == -1)
	{
		for (size_t i = 0; i < Nodes.size(); i++)
		{
			if (Nodes[i] == Node)
				Index = static_cast<int>(i);
		}
	}

	if (Index < 0 || Index >= Nodes.size())
		return;

#ifdef VISUAL_NODE_SYSTEM_BUILD_EXECUTION_FLOW_NODES
	// Remove node from LastExecutedNodes vector.
	LastExecutedNodes.erase(std::remove(LastExecutedNodes.begin(), LastExecutedNodes.end(), Nodes[Index]), LastExecutedNodes.end());
#endif

	// Node is removed from the list before it is destroyed, destruction of a node can delete other nodes of this area and shift indices.
	VisNodeSys::Node* NodeToDelete = Nodes[Index];
	Nodes.erase(Nodes.begin() + Index, Nodes.begin() + Index + 1);
	delete NodeToDelete;
}

void NodeArea::RemoveStaleSelectionAndHoverReferences()
{
	for (size_t i = 0; i < SelectedNodes.size(); i++)
	{
		if (GetNodeByID(SelectedNodes[i]->GetID()) == nullptr)
		{
			SelectedNodes.erase(SelectedNodes.begin() + i);
			i--;
		}
	}

	for (size_t i = 0; i < SelectedConnections.size(); i++)
	{
		bool bFound = false;
		for (size_t j = 0; j < Connections.size(); j++)
		{
			if (SelectedConnections[i] == Connections[j])
			{
				bFound = true;
				break;
			}
		}

		if (!bFound)
		{
			SelectedConnections.erase(SelectedConnections.begin() + i);
			i--;
		}
	}

	for (size_t i = 0; i < SelectedRerouteNodes.size(); i++)
	{
		bool bFound = false;
		for (size_t j = 0; j < Connections.size() && !bFound; j++)
		{
			for (RerouteNode* CurrentReroute : Connections[j]->RerouteNodes)
			{
				if (SelectedRerouteNodes[i] == CurrentReroute)
				{
					bFound = true;
					break;
				}
			}
		}

		if (!bFound)
		{
			SelectedRerouteNodes.erase(SelectedRerouteNodes.begin() + i);
			i--;
		}
	}

	if (!IsNull(HoveredNodeID) && GetNodeByID(HoveredNodeID) == nullptr)
		HoveredNodeID = FEUUID();

	if (HoveredConnection != nullptr)
	{
		bool bFound = false;
		for (size_t j = 0; j < Connections.size(); j++)
		{
			if (HoveredConnection == Connections[j])
			{
				bFound = true;
				break;
			}
		}

		if (!bFound)
			HoveredConnection = nullptr;
	}

	if (RerouteNodeHovered != nullptr)
	{
		bool bFound = false;
		for (size_t j = 0; j < Connections.size() && !bFound; j++)
		{
			for (RerouteNode* CurrentReroute : Connections[j]->RerouteNodes)
			{
				if (RerouteNodeHovered == CurrentReroute)
				{
					bFound = true;
					break;
				}
			}
		}

		if (!bFound)
			RerouteNodeHovered = nullptr;
	}

	if (!IsNull(SocketHoveredID) && GetHoveredSocket() == nullptr)
		SetSocketHovered(nullptr);

	if (!IsNull(SocketLookingForConnectionID) && GetSocketLookingForConnection() == nullptr)
		SetSocketLookingForConnection(nullptr);

#ifdef VISUAL_NODE_SYSTEM_BUILD_EXECUTION_FLOW_NODES
	for (size_t i = 0; i < LastExecutedNodes.size(); i++)
	{
		if (GetNodeByID(LastExecutedNodes[i]->GetID()) == nullptr)
		{
			LastExecutedNodes.erase(LastExecutedNodes.begin() + i);
			i--;
		}
	}
#endif
}

void NodeArea::PropagateUpdateToConnectedNodes(const Node* CallerNode) const
{
	if (CallerNode == nullptr)
		return;

	if (!NODE_SYSTEM.BeginExecutionEvent())
		return;

	NodeSystem::ExecutionEventScope EventScope;

	// An UPDATE handler may delete nodes and connections, so connections are kept by IDs and looked up before each notification.
	auto GetConnectionRecords = [&](const std::vector<NodeSocket*>& Sockets) {
		std::vector<ConnectionRecord> Records;
		for (size_t i = 0; i < Sockets.size(); i++)
		{
			const std::vector<Connection*> SocketConnections = GetAllConnections(Sockets[i]);
			for (size_t j = 0; j < SocketConnections.size(); j++)
				Records.push_back({ SocketConnections[j]->Out->GetParent()->GetID(), SocketConnections[j]->Out->GetID(), SocketConnections[j]->In->GetParent()->GetID(), SocketConnections[j]->In->GetID() });
		}

		return Records;
	};

	const std::vector<ConnectionRecord> ConnectionsToInputs = GetConnectionRecords(CallerNode->Input);
	const std::vector<ConnectionRecord> ConnectionsFromOutputs = GetConnectionRecords(CallerNode->Output);

	for (size_t i = 0; i < ConnectionsToInputs.size(); i++)
	{
		NodeSocket* OutSocket = GetSocketByID(ConnectionsToInputs[i].OutNodeID, ConnectionsToInputs[i].OutSocketID);
		NodeSocket* InSocket = GetSocketByID(ConnectionsToInputs[i].InNodeID, ConnectionsToInputs[i].InSocketID);
		if (OutSocket == nullptr || InSocket == nullptr || GetConnection(OutSocket, InSocket) == nullptr)
			continue;

		OutSocket->GetParent()->SocketEvent(OutSocket, InSocket, UPDATE);
	}

	for (size_t i = 0; i < ConnectionsFromOutputs.size(); i++)
	{
		NodeSocket* OutSocket = GetSocketByID(ConnectionsFromOutputs[i].OutNodeID, ConnectionsFromOutputs[i].OutSocketID);
		NodeSocket* InSocket = GetSocketByID(ConnectionsFromOutputs[i].InNodeID, ConnectionsFromOutputs[i].InSocketID);
		if (OutSocket == nullptr || InSocket == nullptr || GetConnection(OutSocket, InSocket) == nullptr)
			continue;

		InSocket->GetParent()->SocketEvent(InSocket, OutSocket, UPDATE);
	}
}

size_t NodeArea::GetConnectionCount() const
{
	return Connections.size();
}

bool NodeArea::IsThisAreaResponsibleFor(const Node* NodeToCheck) const
{
	if (NodeToCheck == nullptr)
		return false;

	if (NodeToCheck->GetParentArea() != this)
		return false;

	Node* NodeInArea = GetNodeByID(NodeToCheck->GetID());
	if (NodeInArea == nullptr)
		return false;

	return true;
}

bool NodeArea::IsThisAreaResponsibleFor(const Node* OutNode, const Node* InNode) const
{
	if (!IsThisAreaResponsibleFor(OutNode) || !IsThisAreaResponsibleFor(InNode))
		return false;

	return true;
}

bool NodeArea::ValidateSocketPair(const Node* OutNode, const FEUUID& OutSocketID, const Node* InNode, const FEUUID& InSocketID) const
{
	if (OutNode == nullptr || InNode == nullptr)
		return false;

	NodeSocket* OutSocket = OutNode->GetSocketByID(OutSocketID);
	NodeSocket* InSocket = InNode->GetSocketByID(InSocketID);
	if (OutSocket == nullptr || InSocket == nullptr)
		return false;

	if (OutSocket->GetFlowDirection() != NodeSocket::SocketFlow::Output || InSocket->GetFlowDirection() != NodeSocket::SocketFlow::Input)
		return false;

	return true;
}

bool NodeArea::TryToConnect(const Node* OutNode, const size_t OutNodeSocketIndex, const Node* InNode, const size_t InNodeSocketIndex)
{
	if (!IsThisAreaResponsibleFor(OutNode, InNode))
		return false;

	if (OutNode->Output.size() <= OutNodeSocketIndex)
		return false;

	if (InNode->Input.size() <= InNodeSocketIndex)
		return false;

	NodeSocket* OutSocket = OutNode->Output[OutNodeSocketIndex];
	NodeSocket* InSocket = InNode->Input[InNodeSocketIndex];

	if (!OutSocket->CanTakeAnotherConnection() || !InSocket->CanTakeAnotherConnection())
		return false;

	char* Message = nullptr;
	const bool bResult = InSocket->GetParent()->CanConnect(InSocket, OutSocket, &Message);
	if (bResult)
	{
		// The BEFORE_CONNECTED callbacks may delete a involved nodes.
		const FEUUID OutNodeID = OutSocket->GetParent()->GetID();
		const FEUUID InNodeID = InSocket->GetParent()->GetID();
		const FEUUID OutSocketID = OutSocket->GetID();
		const FEUUID InSocketID = InSocket->GetID();

		auto RevalidateSockets = [&]() -> bool {
			OutSocket = GetSocketByID(OutNodeID, OutSocketID);
			InSocket = GetSocketByID(InNodeID, InSocketID);

			return OutSocket != nullptr && InSocket != nullptr;
		};

		PropagateNodeEventsCallbacks(OutSocket->GetParent(), BEFORE_CONNECTED);
		if (!RevalidateSockets())
			return false;

		PropagateNodeEventsCallbacks(InSocket->GetParent(), BEFORE_CONNECTED);
		if (!RevalidateSockets())
			return false;

		// Callbacks may have altered the graph, the connection must still be valid.
		if (!OutSocket->CanTakeAnotherConnection() || !InSocket->CanTakeAnotherConnection())
			return false;

		if (!InSocket->GetParent()->CanConnect(InSocket, OutSocket, nullptr))
			return false;

		OutSocket->ConnectedSockets.push_back(InSocket);
		InSocket->ConnectedSockets.push_back(OutSocket);

		Connections.push_back(new Connection(OutSocket, InSocket));

		// Revalidate before each notification, a callback or SocketEvent may delete a node and free its socket.
		if (RevalidateSockets())
			OutSocket->GetParent()->SocketEvent(OutSocket, InSocket, CONNECTED);
		if (RevalidateSockets())
			InSocket->GetParent()->SocketEvent(InSocket, OutSocket, CONNECTED);

		if (RevalidateSockets())
			PropagateNodeEventsCallbacks(OutSocket->GetParent(), AFTER_CONNECTED);
		if (RevalidateSockets())
			PropagateNodeEventsCallbacks(InSocket->GetParent(), AFTER_CONNECTED);
	}

	return bResult;
}

bool NodeArea::TryToDisconnect(const Node* OutNode, size_t OutNodeSocketIndex, const Node* InNode, size_t InNodeSocketIndex)
{
	if (!IsThisAreaResponsibleFor(OutNode, InNode))
		return false;

	if (OutNode->Output.size() <= OutNodeSocketIndex)
		return false;

	if (InNode->Input.size() <= InNodeSocketIndex)
		return false;

	NodeSocket* OutSocket = OutNode->Output[OutNodeSocketIndex];
	NodeSocket* InSocket = InNode->Input[InNodeSocketIndex];

	Connection* Connection = GetConnection(OutSocket, InSocket);
	if (Connection == nullptr)
		return false;

	Delete(Connection);
	return true;
}

bool NodeArea::TryToDisconnect(const Node* OutNode, const FEUUID& OutSocketID, const Node* InNode, const FEUUID& InSocketID)
{
	if (!IsThisAreaResponsibleFor(OutNode, InNode))
		return false;

	if (!ValidateSocketPair(OutNode, OutSocketID, InNode, InSocketID))
		return false;
	
	return TryToDisconnect(OutNode, OutNode->GetSocketIndexByID(OutSocketID), InNode, InNode->GetSocketIndexByID(InSocketID));
}

bool NodeArea::TryToDisconnect(const Node* Node, const FEUUID& SocketID)
{
	if (Node == nullptr || Node->GetParentArea() != this)
		return false;

	const NodeSocket* Socket = Node->GetSocketByID(SocketID);
	if (Socket == nullptr)
		return false;

	std::vector<Connection*> Connections = GetAllConnections(Socket);
	bool bResult = !Connections.empty();
	for (size_t i = 0; i < Connections.size(); i++)
		Delete(Connections[i]);
	
	return bResult;
}

bool NodeArea::IsConnected(const Node* OutNode, size_t OutNodeSocketIndex, const Node* InNode, size_t InNodeSocketIndex)
{
	if (!IsThisAreaResponsibleFor(OutNode, InNode))
		return false;

	if (OutNode->Output.size() <= OutNodeSocketIndex)
		return false;

	if (InNode->Input.size() <= InNodeSocketIndex)
		return false;

	NodeSocket* OutSocket = OutNode->Output[OutNodeSocketIndex];
	NodeSocket* InSocket = InNode->Input[InNodeSocketIndex];

	Connection* Connection = GetConnection(OutSocket, InSocket);
	if (Connection == nullptr)
		return false;

	for (size_t i = 0; i < OutSocket->ConnectedSockets.size(); i++)
	{
		if (OutSocket->ConnectedSockets[i] == InSocket)
			return true;
	}

	return false;
}

bool NodeArea::IsConnected(const Node* OutNode, const FEUUID& OutSocketID, const Node* InNode, const FEUUID& InSocketID)
{
	if (!IsThisAreaResponsibleFor(OutNode, InNode))
		return false;

	if (!ValidateSocketPair(OutNode, OutSocketID, InNode, InSocketID))
		return false;

	return IsConnected(OutNode, OutNode->GetSocketIndexByID(OutSocketID), InNode, InNode->GetSocketIndexByID(InSocketID));
}

bool NodeArea::IsConnected(const Node* FirstNode, const Node* SecondNode)
{
	if (FirstNode == nullptr || SecondNode == nullptr)
		return false;

	for (size_t i = 0; i < FirstNode->Input.size(); i++)
	{
		auto Connections = GetAllConnections(FirstNode->Input[i]);
		for (size_t j = 0; j < Connections.size(); j++)
		{
			if (Connections[j]->Out->GetParent() == SecondNode)
				return true;
		}
	}

	for (size_t i = 0; i < FirstNode->Output.size(); i++)
	{
		auto Connections = GetAllConnections(FirstNode->Output[i]);
		for (size_t j = 0; j < Connections.size(); j++)
		{
			if (Connections[j]->In->GetParent() == SecondNode)
				return true;
		}
	}

	return false;
}

void NodeArea::RunOnEachNode(const std::function<void(Node*)>& Function)
{
	if (Function == nullptr)
		return;

	// The function may delete or add nodes, so it runs on the nodes that are in the area now, looked up by IDs before each call.
	std::vector<FEUUID> NodeIDs;
	for (size_t i = 0; i < Nodes.size(); i++)
		NodeIDs.push_back(Nodes[i]->GetID());

	for (size_t i = 0; i < NodeIDs.size(); i++)
	{
		Node* CurrentNode = GetNodeByID(NodeIDs[i]);
		if (CurrentNode != nullptr)
			Function(CurrentNode);
	}
}

void NodeArea::RunOnEachConnectedNode(Node* StartNode, const std::function<void(Node*)>& Function)
{
	if (StartNode == nullptr || Function == nullptr)
		return;

	// The function may delete nodes, so nodes are kept by IDs and looked up before each call.
	std::unordered_set<FEUUID> SeenNodeIDs;
	std::vector<FEUUID> NodeIDsToVisit;
	auto GetConnectedNodeIDs = [](const Node* CurrentNode) {
		std::vector<FEUUID> Result;
		const std::vector<Node*> ConnectedNodes = CurrentNode->GetNodesConnectedToOutput();
		for (size_t i = 0; i < ConnectedNodes.size(); i++)
			Result.push_back(ConnectedNodes[i]->GetID());

		return Result;
	};

	auto AddToVisit = [&](const std::vector<FEUUID>& NodeIDs) {
		for (size_t i = 0; i < NodeIDs.size(); i++)
		{
			if (SeenNodeIDs.insert(NodeIDs[i]).second)
				NodeIDsToVisit.push_back(NodeIDs[i]);
		}
	};

	AddToVisit(GetConnectedNodeIDs(StartNode));
	for (size_t i = 0; i < NodeIDsToVisit.size(); i++)
	{
		const FEUUID CurrentNodeID = NodeIDsToVisit[i];
		Node* CurrentNode = GetNodeByID(CurrentNodeID);
		if (CurrentNode == nullptr)
			continue;

		const std::vector<FEUUID> ConnectedNodeIDsBeforeCall = GetConnectedNodeIDs(CurrentNode);
		Function(CurrentNode);

		// When the function deleted the node, the nodes it was connected to are still visited.
		const Node* NodeAfterCall = GetNodeByID(CurrentNodeID);
		AddToVisit(NodeAfterCall != nullptr ? GetConnectedNodeIDs(NodeAfterCall) : ConnectedNodeIDsBeforeCall);
	}
}

bool NodeArea::TryToConnect(const Node* OutNode, const FEUUID& OutSocketID, const Node* InNode, const FEUUID& InSocketID)
{
	if (!IsThisAreaResponsibleFor(OutNode, InNode))
		return false;

	if (!ValidateSocketPair(OutNode, OutSocketID, InNode, InSocketID))
		return false;

	return TryToConnect(OutNode, OutNode->GetSocketIndexByID(OutSocketID), InNode, InNode->GetSocketIndexByID(InSocketID));
}

bool NodeArea::TriggerSocketEvent(NodeSocket* CallerNodeSocket, NodeSocket* TriggeredNodeSocket, NODE_SOCKET_EVENT EventType)
{
	if (CallerNodeSocket == nullptr || TriggeredNodeSocket == nullptr)
		return false;

	if (EventType != EXECUTE && EventType != UPDATE)
		return false;

	if (TriggeredNodeSocket->GetParent() == nullptr)
		return false;

	if (!NODE_SYSTEM.BeginExecutionEvent())
		return false;

	NodeSystem::ExecutionEventScope EventScope;

#ifdef VISUAL_NODE_SYSTEM_BUILD_EXECUTION_FLOW_NODES
	if (EventType == EXECUTE && Settings.bSaveExecutedNodes)
		LastExecutedNodes.push_back(TriggeredNodeSocket->GetParent());
#endif
	TriggeredNodeSocket->GetParent()->SocketEvent(TriggeredNodeSocket, CallerNodeSocket, EventType);

	return true;
}

bool NodeArea::TriggerSocketEvent(NodeSocket* CallerNodeSocket, NODE_SOCKET_EVENT EventType)
{
	if (CallerNodeSocket == nullptr || CallerNodeSocket->GetParent() == nullptr || CallerNodeSocket->GetParent()->GetParentArea() != this)
		return false;

	if (EventType != EXECUTE && EventType != UPDATE)
		return false;

	if (!NODE_SYSTEM.BeginExecutionEvent())
		return false;

	NodeSystem::ExecutionEventScope EventScope;

	// An event handler may delete nodes and connections, so connections are kept by IDs and looked up before each event.
	const FEUUID CallerSocketID = CallerNodeSocket->GetID();
	std::vector<ConnectionRecord> Records;
	const std::vector<Connection*> SocketConnections = GetAllConnections(CallerNodeSocket);
	for (size_t i = 0; i < SocketConnections.size(); i++)
		Records.push_back({ SocketConnections[i]->Out->GetParent()->GetID(), SocketConnections[i]->Out->GetID(), SocketConnections[i]->In->GetParent()->GetID(), SocketConnections[i]->In->GetID() });

	for (size_t i = 0; i < Records.size(); i++)
	{
		NodeSocket* OutSocket = GetSocketByID(Records[i].OutNodeID, Records[i].OutSocketID);
		NodeSocket* InSocket = GetSocketByID(Records[i].InNodeID, Records[i].InSocketID);
		if (OutSocket == nullptr || InSocket == nullptr || GetConnection(OutSocket, InSocket) == nullptr)
			continue;

		const bool bCallerIsOutput = OutSocket->GetID() == CallerSocketID;
		if (!TriggerSocketEvent(bCallerIsOutput ? OutSocket : InSocket, bCallerIsOutput ? InSocket : OutSocket, EventType))
			return false;
	}

	return true;
}

bool NodeArea::TriggerOrphanSocketEvent(Node* Node, NODE_SOCKET_EVENT EventType)
{
	if (Node == nullptr)
		return false;

	if (EventType != EXECUTE)
		return false;

	if (Node->GetParentArea() != this)
		return false;

	if (!NODE_SYSTEM.BeginExecutionEvent())
		return false;

	NodeSystem::ExecutionEventScope EventScope;

#ifdef VISUAL_NODE_SYSTEM_BUILD_EXECUTION_FLOW_NODES
	if (EventType == EXECUTE && Settings.bSaveExecutedNodes)
		LastExecutedNodes.push_back(Node);
#endif

	// Synthesise an OwnSocket for SocketEvent dispatch.
	// Prevents crash if SocketEvent implementation accesses the connected socket.
	NodeSocket* SimulatedSourceSocket = nullptr;

	// First try to find an EXECUTE input socket.
	size_t InputCount = Node->GetInputSocketCount();
	for (size_t i = 0; i < InputCount; i++)
	{
		NodeSocket* CurrentSocket = Node->GetSocketByIndex(static_cast<int>(i), NodeSocket::SocketFlow::Input);
		if (CurrentSocket == nullptr)
			continue;

		const std::vector<std::string>& AllowedTypes = CurrentSocket->GetAllowedTypes();
		bool bIsExecute = false;
		for (size_t j = 0; j < AllowedTypes.size(); j++)
		{
			if (AllowedTypes[j] == "EXECUTE")
			{
				bIsExecute = true;
				break;
			}
		}

		if (bIsExecute)
		{
			SimulatedSourceSocket = CurrentSocket;
			break;
		}
	}

	// If no EXECUTE input socket was found, try to find an EXECUTE output socket.
	if (SimulatedSourceSocket == nullptr)
	{
		size_t OutputCount = Node->GetOutputSocketCount();
		for (size_t i = 0; i < OutputCount; i++)
		{
			NodeSocket* CurrentSocket = Node->GetSocketByIndex(static_cast<int>(i), NodeSocket::SocketFlow::Output);
			if (CurrentSocket == nullptr)
				continue;

			const std::vector<std::string>& AllowedTypes = CurrentSocket->GetAllowedTypes();
			bool bIsExecute = false;
			for (size_t j = 0; j < AllowedTypes.size(); j++)
			{
				if (AllowedTypes[j] == "EXECUTE")
				{
					bIsExecute = true;
					break;
				}
			}

			if (bIsExecute)
			{
				SimulatedSourceSocket = CurrentSocket;
				break;
			}
		}
	}

	Node->SocketEvent(SimulatedSourceSocket, nullptr, EventType);
	return true;
}

RerouteNode* NodeArea::AddRerouteNode(Connection* Connection, size_t SegmentToDivide, ImVec2 Position)
{
	if (Connection == nullptr)
		return nullptr;

	if (Connection->RerouteNodes.empty() && SegmentToDivide != 0)
		return nullptr;

	RerouteNode* NewReroute = new RerouteNode();
	NewReroute->ID = GenerateID();
	NewReroute->Parent = Connection;
	NewReroute->Position = Position;

	if (Connection->RerouteNodes.empty())
	{
		NewReroute->BeginSocket = Connection->Out;
		NewReroute->EndSocket = Connection->In;

		Connection->RerouteNodes.push_back(NewReroute);
		return NewReroute;
	}
	else
	{
		std::vector<ConnectionSegment> ConnectionSegments = GetConnectionSegments(Connection);
		if (SegmentToDivide < 0 || SegmentToDivide >= ConnectionSegments.size())
		{
			delete NewReroute;
			return nullptr;
		}

		for (size_t i = 0; i < ConnectionSegments.size(); i++)
		{
			if (i == SegmentToDivide)
			{
				if (i == 0)
				{
					NewReroute->BeginSocket = ConnectionSegments[i].BeginSocket;
				}
				else
				{
					NewReroute->BeginReroute = Connection->RerouteNodes[i - 1];
					Connection->RerouteNodes[i - 1]->EndSocket = nullptr;
					Connection->RerouteNodes[i - 1]->EndReroute = NewReroute;
				}

				if (i < Connection->RerouteNodes.size())
				{
					Connection->RerouteNodes[i]->BeginSocket = nullptr;
					Connection->RerouteNodes[i]->BeginReroute = NewReroute;
				}

				NewReroute->EndSocket = ConnectionSegments[i].EndSocket;
				NewReroute->EndReroute = ConnectionSegments[i].EndReroute;

				Connection->RerouteNodes.insert(Connection->RerouteNodes.begin() + i, NewReroute);
				return NewReroute;
			}
		}
	}

	delete NewReroute;
	return nullptr;
}


std::vector<std::pair<ImVec2, ImVec2>> NodeArea::GetConnectionSegments(const Node* OutNode, size_t OutNodeSocketIndex, const Node* InNode, size_t InNodeSocketIndex) const
{
	std::vector<std::pair<ImVec2, ImVec2>> Result;
	if (!IsThisAreaResponsibleFor(OutNode, InNode))
		return Result;

	if (OutNode->Output.size() <= OutNodeSocketIndex)
		return Result;

	if (InNode->Input.size() <= InNodeSocketIndex)
		return Result;

	Connection* Connection = GetConnection(OutNode->Output[OutNodeSocketIndex], InNode->Input[InNodeSocketIndex]);
	if (Connection == nullptr)
		return Result;

	std::vector<ConnectionSegment> ConnectionSegments = GetConnectionSegments(Connection);
	for (size_t i = 0; i < ConnectionSegments.size(); i++)
	{
		Result.push_back(std::make_pair(ConnectionSegments[i].Begin, ConnectionSegments[i].End));
	}

	return Result;
}

std::vector<std::pair<ImVec2, ImVec2>> NodeArea::GetConnectionSegments(const Node* OutNode, const FEUUID& OutSocketID, const Node* InNode, const FEUUID& InSocketID) const
{
	std::vector<std::pair<ImVec2, ImVec2>> Result;
	if (!IsThisAreaResponsibleFor(OutNode, InNode))
		return Result;

	if (!ValidateSocketPair(OutNode, OutSocketID, InNode, InSocketID))
		return Result;

	return GetConnectionSegments(OutNode, OutNode->GetSocketIndexByID(OutSocketID), InNode, InNode->GetSocketIndexByID(InSocketID));
}

RerouteNode* NodeArea::GetRerouteNodeByID(const FEUUID& ID) const
{
	for (size_t i = 0; i < Connections.size(); i++)
	{
		for (size_t j = 0; j < Connections[i]->RerouteNodes.size(); j++)
		{
			if (Connections[i]->RerouteNodes[j]->ID == ID)
				return Connections[i]->RerouteNodes[j];
		}
	}

	return nullptr;
}

RerouteNode* NodeArea::AddRerouteNodeToConnection(const Node* OutNode, size_t OutNodeSocketIndex, const Node* InNode, size_t InNodeSocketIndex, size_t SegmentToDivide, ImVec2 Position)
{
	if (!IsThisAreaResponsibleFor(OutNode, InNode))
		return nullptr;

	if (OutNode->Output.size() <= OutNodeSocketIndex)
		return nullptr;

	if (InNode->Input.size() <= InNodeSocketIndex)
		return nullptr;

	Connection* Connection = GetConnection(OutNode->Output[OutNodeSocketIndex], InNode->Input[InNodeSocketIndex]);
	if (Connection == nullptr)
		return nullptr;

	return AddRerouteNode(Connection, SegmentToDivide, Position);
}

RerouteNode* NodeArea::AddRerouteNodeToConnection(const Node* OutNode, const FEUUID& OutSocketID, const Node* InNode, const FEUUID& InSocketID, size_t SegmentToDivide, ImVec2 Position)
{
	if (!IsThisAreaResponsibleFor(OutNode, InNode))
		return nullptr;

	if (!ValidateSocketPair(OutNode, OutSocketID, InNode, InSocketID))
		return nullptr;

	return AddRerouteNodeToConnection(OutNode, OutNode->GetSocketIndexByID(OutSocketID), InNode, InNode->GetSocketIndexByID(InSocketID), SegmentToDivide, Position);
}

GroupComment* NodeArea::GetGroupCommentByID(const FEUUID& GroupCommentID) const
{
	for (size_t i = 0; i < GroupComments.size(); i++)
	{
		if (GroupComments[i]->GetID() == GroupCommentID)
			return GroupComments[i];
	}

	return nullptr;
}

std::vector<GroupComment*> NodeArea::GetGroupCommentsByName(std::string GroupCommentName) const
{
	std::vector<GroupComment*> Result;
	for (size_t i = 0; i < GroupComments.size(); i++)
	{
		if (GroupComments[i]->GetCaption() == GroupCommentName)
			Result.push_back(GroupComments[i]);
	}

	return Result;
}

bool NodeArea::AddGroupComment(GroupComment* NewGroupComment)
{
	if (NewGroupComment == nullptr)
		return false;

	if (NewGroupComment->GetParentArea() != nullptr)
		return false;

	if (GetGroupCommentByID(NewGroupComment->GetID()) != nullptr)
		return false;

	NewGroupComment->ParentArea = this;
	GroupComments.push_back(NewGroupComment);
	return true;
}

bool NodeArea::Delete(GroupComment* GroupComment)
{
	if (GroupComment == nullptr)
		return false;

	if (GroupCommentHovered == GroupComment)
		GroupCommentHovered = nullptr;

	UnSelect(GroupComment);

	for (size_t i = 0; i < GroupComments.size(); i++)
	{
		if (GroupComments[i] == GroupComment)
		{
			GroupComments.erase(GroupComments.begin() + i);
			delete GroupComment;
			return true;
		}
	}

	return false;
}

size_t NodeArea::GetGroupCommentCount() const
{
	return GroupComments.size();
}

std::vector<Node*> NodeArea::GetNodesInGroupComment(GroupComment* GroupCommentToCheck) const
{
	std::vector<Node*> Result;
	if (GroupCommentToCheck == nullptr)
		return Result;

	if (GroupCommentToCheck->GetParentArea() != this)
		return Result;

	for (size_t i = 0; i < Nodes.size(); i++)
	{
		if (Nodes[i]->GetStyle() == DEFAULT)
		{
			if (IsSecondRectInsideFirstOne(GroupCommentToCheck->GetPosition(), GroupCommentToCheck->GetSize(), Nodes[i]->GetPosition(), Nodes[i]->GetSize()))
				Result.push_back(Nodes[i]);
		}
		else if (Nodes[i]->GetStyle() == CIRCLE)
		{
			if (IsSecondRectInsideFirstOne(GroupCommentToCheck->GetPosition(), GroupCommentToCheck->GetSize(), Nodes[i]->GetPosition(), ImVec2(NODE_DIAMETER, NODE_DIAMETER)))
				Result.push_back(Nodes[i]);
		}
	}

	return Result;
}

std::vector<RerouteNode*> NodeArea::GetRerouteNodesInGroupComment(GroupComment* GroupCommentToCheck) const
{
	std::vector<RerouteNode*> Result;
	if (GroupCommentToCheck == nullptr)
		return Result;

	if (GroupCommentToCheck->GetParentArea() != this)
		return Result;

	for (size_t i = 0; i < Connections.size(); i++)
	{
		for (size_t j = 0; j < Connections[i]->RerouteNodes.size(); j++)
		{
			const ImVec2 ReroutePosition = Connections[i]->RerouteNodes[j]->Position;
			if (IsSecondRectInsideFirstOne(GroupCommentToCheck->GetPosition(), GroupCommentToCheck->GetSize(), ReroutePosition, ImVec2(GetRerouteNodeSize() / Zoom, GetRerouteNodeSize() / Zoom)))
				Result.push_back(Connections[i]->RerouteNodes[j]);
		}
	}

	return Result;
}

std::vector<GroupComment*> NodeArea::GetGroupCommentsInGroupComment(GroupComment* GroupCommentToCheck) const
{
	std::vector<GroupComment*> Result;
	if (GroupCommentToCheck == nullptr)
		return Result;

	if (GroupCommentToCheck->GetParentArea() != this)
		return Result;

	for (size_t i = 0; i < GroupComments.size(); i++)
	{
		if (GroupComments[i] == GroupCommentToCheck)
			continue;

		if (IsSecondRectInsideFirstOne(GroupCommentToCheck->GetPosition(), GroupCommentToCheck->GetSize(), GroupComments[i]->GetPosition(), GroupComments[i]->GetSize()))
			Result.push_back(GroupComments[i]);
	}

	return Result;
}

void NodeArea::AttachElementsToGroupComment(GroupComment* Comment)
{
	Comment->AttachedNodeIDs.clear();
	Comment->AttachedRerouteNodeIDs.clear();
	Comment->AttachedGroupCommentIDs.clear();

	if (!Comment->bMoveElementsWithComment)
		return;

	for (Node* CurrentNode : GetNodesInGroupComment(Comment))
		Comment->AttachedNodeIDs.push_back(CurrentNode->GetID());

	for (RerouteNode* CurrentReroute : GetRerouteNodesInGroupComment(Comment))
		Comment->AttachedRerouteNodeIDs.push_back(CurrentReroute->GetID());

	for (GroupComment* CurrentComment : GetGroupCommentsInGroupComment(Comment))
		Comment->AttachedGroupCommentIDs.push_back(CurrentComment->GetID());
}

size_t NodeArea::GetGroupCommentAttachedNodeCount(const GroupComment* GroupComment) const
{
	if (GroupComment == nullptr)
		return 0;

	return GroupComment->AttachedNodeIDs.size();
}

size_t NodeArea::GetRerouteConnectionCount() const
{
	size_t Count = 0;
	for (size_t i = 0; i < Connections.size(); i++)
		Count += Connections[i]->RerouteNodes.size();
	
	return Count;
}

bool NodeArea::IsRerouteNodeValid(const RerouteNode* RerouteNode)
{
	if (RerouteNode == nullptr)
		return false;

	if (RerouteNode->Parent == nullptr)
		return false;

	if (RerouteNode->Parent->In == nullptr || RerouteNode->Parent->Out == nullptr)
		return false;

	if (RerouteNode->BeginSocket == nullptr && RerouteNode->BeginReroute == nullptr)
		return false;

	if (RerouteNode->BeginSocket != nullptr && RerouteNode->BeginReroute != nullptr)
		return false;

	if (RerouteNode->EndSocket == nullptr && RerouteNode->EndReroute == nullptr)
		return false;

	if (RerouteNode->EndSocket != nullptr && RerouteNode->EndReroute != nullptr)
		return false;

	return true;
}

bool NodeArea::IsRerouteChainValid(const Connection* Connection)
{
	if (Connection == nullptr)
		return false;

	const std::vector<RerouteNode*>& RerouteNodes = Connection->RerouteNodes;
	for (size_t i = 0; i < RerouteNodes.size(); i++)
	{
		if (!IsRerouteNodeValid(RerouteNodes[i]))
			return false;

		// The first reroute node begins at the out socket, every other one at the reroute node before it.
		if (i == 0 ? RerouteNodes[i]->BeginSocket != Connection->Out : RerouteNodes[i]->BeginReroute != RerouteNodes[i - 1])
			return false;

		// The last reroute node ends at the in socket, every other one at the reroute node after it.
		if (i + 1 == RerouteNodes.size() ? RerouteNodes[i]->EndSocket != Connection->In : RerouteNodes[i]->EndReroute != RerouteNodes[i + 1])
			return false;
	}

	return true;
}

bool NodeArea::DeleteByID(const FEUUID& ID)
{
	Node* FoundNode = GetNodeByID(ID);
	if (FoundNode != nullptr)
		return Delete(FoundNode);

	GroupComment* FoundGroupComment = GetGroupCommentByID(ID);
	if (FoundGroupComment != nullptr)
	{
		Delete(FoundGroupComment);
		return true;
	}

	return DeleteRerouteNodeByID(ID);
}

NodeArea* NodeArea::GetParent() const
{
	NodeArea* Result = nullptr;

	std::vector<SubAreaInputNode*> SubAreaInputNodes = GetNodesByType<SubAreaInputNode>();
	if (!SubAreaInputNodes.empty())
		Result = SubAreaInputNodes[0]->GetOwningParentArea();

	return Result;
}

bool NodeArea::IsChildOf(const NodeArea* PotentialParent) const
{
	if (PotentialParent == nullptr)
		return false;

	// Track visited areas to guard against cycles.
	std::vector<NodeArea*> Visited;
	NodeArea* Parent = GetParent();
	while (Parent != nullptr)
	{
		if (Parent == PotentialParent)
			return true;

		if (NODE_SYSTEM.IsInAListOfAreas(Parent, Visited))
			break;
		Visited.push_back(Parent);

		Parent = Parent->GetParent();
	}

	return false;
}

bool NodeArea::IsParentOf(const NodeArea* PotentialChild) const
{
	if (PotentialChild == nullptr)
		return false;

	return PotentialChild->IsChildOf(this);
}

size_t NodeArea::GetImediateChildrenCount() const
{
	std::vector<SubAreaNode*> SubAreaNodes = GetNodesByType<SubAreaNode>();
	return SubAreaNodes.size();
}

size_t NodeArea::GetRecursiveChildCount() const
{
	size_t Count = GetImediateChildrenCount();

	// Track visited areas to guard against cycles.
	std::vector<NodeArea*> Visited;
	std::vector<NodeArea*> ToVisit = GetImediateChildren();
	for (size_t i = 0; i < ToVisit.size(); i++)
	{
		NodeArea* CurrentArea = ToVisit[i];
		if (CurrentArea == nullptr || NODE_SYSTEM.IsInAListOfAreas(CurrentArea, Visited))
			continue;

		Visited.push_back(CurrentArea);
		Count += CurrentArea->GetImediateChildrenCount();

		std::vector<NodeArea*> Grandchildren = CurrentArea->GetImediateChildren();
		ToVisit.insert(ToVisit.end(), Grandchildren.begin(), Grandchildren.end());
	}

	return Count;
}

std::vector<NodeArea*> NodeArea::GetImediateChildren() const
{
	std::vector<NodeArea*> Result;
	std::vector<SubAreaNode*> SubAreaNodes = GetNodesByType<SubAreaNode>();
	for (size_t i = 0; i < SubAreaNodes.size(); i++)
	{
		NodeArea* ChildArea = SubAreaNodes[i]->GetOwnedArea();
		if (ChildArea == nullptr)
			continue;

		Result.push_back(ChildArea);
	}

	return Result;
}

std::vector<NodeArea*> NodeArea::GetRecursiveChildren() const
{
	std::vector<NodeArea*> Result;

	// Track visited areas to guard against cycles.
	std::vector<NodeArea*> ToVisit = GetImediateChildren();
	for (size_t i = 0; i < ToVisit.size(); i++)
	{
		NodeArea* CurrentArea = ToVisit[i];
		if (CurrentArea == nullptr || NODE_SYSTEM.IsInAListOfAreas(CurrentArea, Result))
			continue;

		Result.push_back(CurrentArea);

		std::vector<NodeArea*> Grandchildren = CurrentArea->GetImediateChildren();
		ToVisit.insert(ToVisit.end(), Grandchildren.begin(), Grandchildren.end());
	}

	return Result;
}