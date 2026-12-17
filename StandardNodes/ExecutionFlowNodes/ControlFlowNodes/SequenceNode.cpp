#include "SequenceNode.h"
#include "../../../SubSystems/VisualNodeArea/VisualNodeArea.h"
using namespace VisNodeSys;

SequenceNode::SequenceNode() : BaseExecutionFlowNode()
{
	Type = "SequenceNode";

	SetStyle(DEFAULT);
	SetName("Sequence");

	TitleBackgroundColor = ImColor(31, 117, 208);
	TitleBackgroundColorHovered = ImColor(35, 145, 255);

	AddSequenceOutput();
	Output.back()->SetCanBeDeletedByUser(false);
	AddSequenceOutput();

	// Extra sequence outputs are user-deletable by design, the EXECUTE input is not.
	for (NodeSocket* Socket : Input)
		Socket->SetCanBeDeletedByUser(false);

	SetSize(ImVec2(150.0f, static_cast<float>(NODE_HEIGHT_PER_SOCKET * std::max(Input.size(), Output.size()))));
}

SequenceNode::SequenceNode(const SequenceNode& Other) : BaseExecutionFlowNode(Other)
{
	SetStyle(DEFAULT);
}

void SequenceNode::AddSequenceOutput()
{
	AddSocket(new NodeSocket(this, "EXECUTE", "Then " + std::to_string(Output.size()), NodeSocket::SocketFlow::Output));
	LimitConnections();
}

void SequenceNode::Draw()
{	
	Node::Draw();

	float Zoom = ParentArea->GetZoomFactor();
	ImVec2 ButtonSize = ImVec2(25.0f * Zoom, 25.0f * Zoom);
	ImGui::SetCursorScreenPos(ImVec2(ImGui::GetCursorScreenPos().x + 35.0f * Zoom, ImGui::GetCursorScreenPos().y + (Size.y - 20.0f) * Zoom - ButtonSize.y / 2));
	if (ImGui::Button("+", ButtonSize))
		AddSequenceOutput();

	SetSize(ImVec2(Size.x, static_cast<float>(NODE_HEIGHT_PER_SOCKET * std::max(Input.size(), Output.size()))));
}

void SequenceNode::SocketEvent(NodeSocket* OwnSocket, NodeSocket* ConnectedSocket, NODE_SOCKET_EVENT EventType)
{
	Node::SocketEvent(OwnSocket,  ConnectedSocket, EventType);

	if (EventType == EXECUTE)
	{
		for (size_t i = 0; i < Output.size(); i++)
		{
			if (Output[i]->GetConnectedSockets().size() > 0)
				ParentArea->TriggerSocketEvent(Output[i], Output[i]->GetConnectedSockets()[0], EXECUTE);
		}
	}
}

bool SequenceNode::CanConnect(NodeSocket* OwnSocket, NodeSocket* CandidateSocket, char** MsgToUser)
{
	if (!Node::CanConnect(OwnSocket, CandidateSocket, nullptr))
		return false;

	return true;
}