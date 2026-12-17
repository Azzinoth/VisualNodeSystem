#include "BaseExecutionFlowNode.h"
using namespace VisNodeSys;

BaseExecutionFlowNode::BaseExecutionFlowNode(bool bIsInputExecuteSocketNeeded) : Node()
{
	Type = "BaseExecutionFlowNode";

	if (bIsInputExecuteSocketNeeded)
		AddSocket(new NodeSocket(this, "EXECUTE", "", NodeSocket::SocketFlow::Input));
}

void BaseExecutionFlowNode::LimitConnections()
{
	const std::vector<std::string> ExecuteType = { "EXECUTE" };

	for (NodeSocket* Socket : Input)
	{
		if (Socket->GetAllowedTypes() != ExecuteType)
			Socket->SetMaxConnections(1);
	}

	for (NodeSocket* Socket : Output)
	{
		if (Socket->GetAllowedTypes() == ExecuteType)
			Socket->SetMaxConnections(1);
	}
}