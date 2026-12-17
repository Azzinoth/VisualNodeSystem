#include "BaseArithmeticOperatorNode.h"
#include "../../../../SubSystems/VisualNodeArea/VisualNodeArea.h"
using namespace VisNodeSys;

BaseArithmeticOperatorNode::BaseArithmeticOperatorNode(std::vector<std::string> AllowedTypes) : BaseExecutionFlowNode()
{
	Type = "BaseArithmeticOperatorNode";

	SetStyle(DEFAULT);
	SetName("Base Arithmetic Operator");

	TitleBackgroundColor = ImColor(31, 117, 208);
	TitleBackgroundColorHovered = ImColor(35, 145, 255);

	AddSocket(new NodeSocket(this, AllowedTypes, "A", NodeSocket::SocketFlow::Input));
	AddSocket(new NodeSocket(this, AllowedTypes, "B", NodeSocket::SocketFlow::Input));

	AddSocket(new NodeSocket(this, "EXECUTE", "", NodeSocket::SocketFlow::Output));
	AddSocket(new NodeSocket(this, AllowedTypes, "Result", NodeSocket::SocketFlow::Output));
	Output[1]->SetFunctionToOutputData(ResultDataGetter);

	SetSize(ImVec2(130.0f, static_cast<float>(NODE_HEIGHT_PER_SOCKET * std::max(Input.size(), Output.size()))));

	// All sockets are structural and must not be user-deletable.
	for (NodeSocket* Socket : Input)
		Socket->SetCanBeDeletedByUser(false);
	for (NodeSocket* Socket : Output)
		Socket->SetCanBeDeletedByUser(false);

	LimitConnections();
}

BaseArithmeticOperatorNode::BaseArithmeticOperatorNode(const BaseArithmeticOperatorNode& Other) : BaseExecutionFlowNode(Other)
{
	SetStyle(DEFAULT);

	OperatorType = Other.OperatorType;

	// Here I am restoring the output data function.
	// Because the function is not serializable, I have to set it manually.
	if (Output.size() > 1 && Output[1] != nullptr)
		Output[1]->SetFunctionToOutputData(ResultDataGetter);
}

Json::Value BaseArithmeticOperatorNode::ToJson()
{
	Json::Value Result = Node::ToJson();

	return Result;
}

bool BaseArithmeticOperatorNode::FromJson(const Json::Value& Json)
{
	bool bResult = Node::FromJson(Json);
	if (!bResult)
		return false;

	// Here I am restoring the output data function.
	// Because the function is not serializable, I have to set it manually.
	if (Output.size() < 2 || Output[1] == nullptr)
		return false;

	Output[1]->SetFunctionToOutputData(ResultDataGetter);

	return true;
}

void BaseArithmeticOperatorNode::Draw()
{	
	Node::Draw();
}

std::string BaseArithmeticOperatorNode::ResolveConnectedSocketType(NodeSocket* ConnectedSocket) const
{
	const std::vector<std::string>& AllowedTypes = ConnectedSocket->GetAllowedTypes();
	if (AllowedTypes.empty())
		return "";

	if (AllowedTypes.size() == 1)
		return AllowedTypes[0];

	// If multi type socket is connected, we need to resolve the type based on the other socket.
	BaseArithmeticOperatorNode* ProducerNode = dynamic_cast<BaseArithmeticOperatorNode*>(ConnectedSocket->GetParent());
	if (ProducerNode != nullptr)
		return ProducerNode->GetActiveINDataType();

	return AllowedTypes[0];
}

std::string BaseArithmeticOperatorNode::GetActiveINDataType()
{
	// Both A and B input sockets are required to determine the active data type.
	if (Input.size() <= 2)
		return "";

	if (Input[1]->GetConnectedSockets().empty() && Input[2]->GetConnectedSockets().empty())
		return "";

	if (Input[1]->GetConnectedSockets().empty() && !Input[2]->GetConnectedSockets().empty())
		return ResolveConnectedSocketType(Input[2]->GetConnectedSockets()[0]);

	if (!Input[1]->GetConnectedSockets().empty() && Input[2]->GetConnectedSockets().empty())
		return ResolveConnectedSocketType(Input[1]->GetConnectedSockets()[0]);

	// If we have both A and B inputs connected, we can check their types.
	std::string AInputType = ResolveConnectedSocketType(Input[1]->GetConnectedSockets()[0]);
	std::string BInputType = ResolveConnectedSocketType(Input[2]->GetConnectedSockets()[0]);

	if (AInputType == BInputType)
		return AInputType;

	return "";
}

void BaseArithmeticOperatorNode::SocketEvent(NodeSocket* OwnSocket, NodeSocket* ConnectedSocket, NODE_SOCKET_EVENT EventType)
{
	Node::SocketEvent(OwnSocket,  ConnectedSocket, EventType);

	if (EventType == EXECUTE)
	{
		Execute();

		if (Output.size() > 0 && Output[0]->GetConnectedSockets().size() > 0)
			ParentArea->TriggerSocketEvent(Output[0], Output[0]->GetConnectedSockets()[0], EXECUTE);
	}
}

bool BaseArithmeticOperatorNode::CanConnect(NodeSocket* OwnSocket, NodeSocket* CandidateSocket, char** MsgToUser)
{
	if (!Node::CanConnect(OwnSocket, CandidateSocket, nullptr))
		return false;

	std::vector<std::string> CandidateAllowedTypes = CandidateSocket->GetAllowedTypes();
	if (CandidateAllowedTypes.size() == 1)
	{
		if (CandidateAllowedTypes[0] != "EXECUTE")
		{
			if (Input.size() > 1 && !Input[1]->GetConnectedSockets().empty())
			{
				std::string AInputType = Input[1]->GetConnectedSockets()[0]->GetAllowedTypes()[0];
				if (AInputType != CandidateAllowedTypes[0])
					return false;
			}

			if (Input.size() > 2 && !Input[2]->GetConnectedSockets().empty())
			{
				std::string BInputType = Input[2]->GetConnectedSockets()[0]->GetAllowedTypes()[0];
				if (BInputType != CandidateAllowedTypes[0])
					return false;
			}
		}

		return true;
	}

	if (CandidateSocket->GetParent() == nullptr)
		return false;

	BaseArithmeticOperatorNode* CandidateNode = dynamic_cast<BaseArithmeticOperatorNode*>(CandidateSocket->GetParent());
	if (CandidateNode == nullptr)
		return false;
	
	std::string CandidateNodeActiveDataType = CandidateNode->GetActiveINDataType();
	// If node already have data type, check if it is the same as candidate node.
	if (!GetActiveINDataType().empty())
	{
		if (CandidateNodeActiveDataType != GetActiveINDataType())
			return false;
	}
	
	return true;
}