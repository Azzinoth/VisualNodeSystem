#include "WhileLoopNode.h"
#include "../../../SubSystems/VisualNodeArea/VisualNodeArea.h"
using namespace VisNodeSys;

WhileLoopNode::WhileLoopNode() : BaseExecutionFlowNode()
{
	Type = "WhileLoopNode";

	SetStyle(DEFAULT);
	SetName("While Loop");

	TitleBackgroundColor = ImColor(31, 117, 208);
	TitleBackgroundColorHovered = ImColor(35, 145, 255);

	AddSocket(new NodeSocket(this, "BOOL", "Condition", NodeSocket::SocketFlow::Input));

	AddSocket(new NodeSocket(this, "EXECUTE", "Loop Body", NodeSocket::SocketFlow::Output));
	AddSocket(new NodeSocket(this, "EXECUTE", "Completed", NodeSocket::SocketFlow::Output));
	
	SetSize(ImVec2(220.0f, static_cast<float>(NODE_HEIGHT_PER_SOCKET * std::max(Input.size(), Output.size()))));

	// All sockets are structural and must not be user-deletable.
	for (NodeSocket* Socket : Input)
		Socket->SetCanBeDeletedByUser(false);
	for (NodeSocket* Socket : Output)
		Socket->SetCanBeDeletedByUser(false);

	LimitConnections();
}

void WhileLoopNode::SocketEvent(NodeSocket* OwnSocket, NodeSocket* ConnectedSocket, NODE_SOCKET_EVENT EventType)
{
	Node::SocketEvent(OwnSocket,  ConnectedSocket, EventType);

	if (EventType == EXECUTE)
	{
		bool bCurrentConditionState = false;
		if (Input.size() > 1 && Input[1]->GetConnectedSockets().size() > 0)
		{
			void* TemporaryData = Input[1]->GetConnectedSockets()[0]->GetData();
			if (TemporaryData != nullptr)
				bCurrentConditionState = *reinterpret_cast<bool*>(TemporaryData);
		}

		while (bCurrentConditionState)
		{
			if (Output.size() > 0 && Output[0]->GetConnectedSockets().size() > 0)
			{
				for (size_t j = 0; j < Output[0]->GetConnectedSockets().size(); j++)
				{
					if (!ParentArea->TriggerSocketEvent(Output[0], Output[0]->GetConnectedSockets()[j], EXECUTE))
						return;
				}
			}

			if (Input.size() > 1 && Input[1]->GetConnectedSockets().size() > 0)
			{
				void* TemporaryData = Input[1]->GetConnectedSockets()[0]->GetData();
				if (TemporaryData != nullptr)
					bCurrentConditionState = *reinterpret_cast<bool*>(TemporaryData);
			}
			else
			{
				bCurrentConditionState = false;
			}
		}

		// After the while loop is done, we will trigger completed socket.
		if (Output.size() > 1 && Output[1]->GetConnectedSockets().size() > 0)
		{
			if (Output[1]->GetConnectedSockets().size() > 0)
			{
				for (size_t j = 0; j < Output[1]->GetConnectedSockets().size(); j++)
				{
					ParentArea->TriggerSocketEvent(Output[1], Output[1]->GetConnectedSockets()[j], EXECUTE);
				}
			}
		}
	}
}