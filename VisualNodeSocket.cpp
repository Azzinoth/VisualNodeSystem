#include "VisualNodeSocket.h"
#include "VisualNodeSystem.h"
using namespace VisNodeSys;

std::unordered_map<std::string, ImColor> NodeSocket::SocketTypeToColorAssociations;

NodeSocket::NodeSocket(Node* Parent, const std::string Type, const std::string Name, SocketFlow Flow, std::function<void* ()> OutputDataFunction)
{
	this->Parent = Parent;
	this->AllowedTypes.push_back(Type);
	StripEmptyTypes(this->AllowedTypes);
	this->Name = Name;
	this->ID = GenerateID();
	this->Flow = Flow;
	if (!OutputDataFunction)
	{
		this->OutputData = []() { return nullptr; };
	}
	else
	{
		this->OutputData = OutputDataFunction;
	}
}

NodeSocket::NodeSocket(Node* Parent, const std::vector<std::string> Types, const std::string Name, SocketFlow Flow, std::function<void* ()> OutputDataFunction)
{
	this->Parent = Parent;
	this->AllowedTypes = Types;
	StripEmptyTypes(this->AllowedTypes);
	this->Name = Name;
	this->ID = GenerateID();
	this->Flow = Flow;
	if (!OutputDataFunction)
	{
		this->OutputData = []() { return nullptr; };
	}
	else
	{
		this->OutputData = OutputDataFunction;
	}
}

void NodeSocket::StripEmptyTypes(std::vector<std::string>& Types)
{
	for (int i = 0; i < static_cast<int>(Types.size()); i++)
	{
		if (Types[i].empty())
		{
			Types.erase(Types.begin() + i, Types.begin() + i + 1);
			i--;
		}
	}
}

FEUUID NodeSocket::GetID() const
{
	return ID;
}

Node* NodeSocket::GetParent() const
{
	return Parent;
}

const std::vector<NodeSocket*>& NodeSocket::GetConnectedSockets() const
{
	return ConnectedSockets;
}

const std::string& NodeSocket::GetName() const
{
	return Name;
}

void NodeSocket::SetName(std::string NewValue)
{
	Name = NewValue;
	SocketMirrorNode* MirrorParent = dynamic_cast<SocketMirrorNode*>(GetParent());
	if (MirrorParent != nullptr)
		NODE_SYSTEM.SyncMirrorNodeSocketName(MirrorParent->GetID(), GetID(), NewValue);
}

const std::vector<std::string>& NodeSocket::GetAllowedTypes() const
{
	return AllowedTypes;
}

NodeSocket::SocketFlow NodeSocket::GetFlowDirection() const
{
	return Flow;
}

void NodeSocket::SetFunctionToOutputData(std::function<void* ()> NewFunction)
{
	if (!NewFunction)
	{
		OutputData = []() { return nullptr; };
	}
	else
	{
		OutputData = NewFunction;
	}
}

void* NodeSocket::GetData()
{
	return OutputData();
}

bool NodeSocket::CanBeDeletedByUser() const
{
	return bCanBeDeletedByUser;
}

void NodeSocket::SetCanBeDeletedByUser(bool NewValue)
{
	bCanBeDeletedByUser = NewValue;
}

unsigned int NodeSocket::GetMaxConnections() const
{
	return MaxConnections;
}

void NodeSocket::SetMaxConnections(unsigned int NewValue)
{
	MaxConnections = NewValue;
}

bool NodeSocket::CanTakeAnotherConnection() const
{
	return ConnectedSockets.size() < MaxConnections;
}

bool NodeSocket::SetAllowedTypes(std::vector<std::string> NewTypes)
{
	StripEmptyTypes(NewTypes);

	SocketMirrorNode* MirrorParent = dynamic_cast<SocketMirrorNode*>(GetParent());
	if (MirrorParent != nullptr)
	{
		if (MirrorParent->IsExecuteSocket(this))
			return false; // We should never change execution socket types.

		AllowedTypes = NewTypes;
		NODE_SYSTEM.SyncMirrorNodeSocketAllowedTypes(MirrorParent->GetID(), GetID(), NewTypes);
	}
	else
	{
		AllowedTypes = NewTypes;
	}

	return !NODE_SYSTEM.RevalidateSocketConnections(this);
}

Connection::Connection(NodeSocket* Out, NodeSocket* In)
{
	this->Out = Out;
	this->In = In;
}

Connection::~Connection()
{
	for (size_t i = 0; i < RerouteNodes.size(); i++)
		delete RerouteNodes[i];
}