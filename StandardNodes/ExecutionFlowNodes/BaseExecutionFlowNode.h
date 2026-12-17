#pragma once

#include "../../VisualNode.h"

#define NODE_HEIGHT_PER_SOCKET 40

class BaseExecutionFlowNode : public VisNodeSys::Node
{
protected:
	// EXECUTE outputs and data inputs take one connection.
	void LimitConnections();
public:
	BaseExecutionFlowNode(bool bIsInputExecuteSocketNeeded = true);
	virtual ~BaseExecutionFlowNode() = default;
};