#include "ExecutionFlowNodesTests.h"
#include <cmath>
#include <limits>
using namespace VisNodeSys;

// Using a fixed seed to make it easier to debug.
#define RANDOM_SEED 42
#define RANDOM_ACTIONS_ITERATIONS 1000

TEST(ExecutionFlowNodesTests, LogicalOperators)
{
	NODE_SYSTEM.Clear();

	const std::unordered_map<std::string, bool> ExpectedNodeValues = {
		// AND part.
		{"5818753A73201D630F6C7E1D", false},
		{"36633B7533453E39795B2D78", false},
		{"5D3A4252263A1006263B4250", false},
		{"52624C1D085C3F23266E7A83", true},
		// OR part.
		{"0F4B5D7C0B3A2B3B5733303A", false},
		{"5B4D1E0B1E3D6F4508453969", true},
		{"497D1C1542325A5230066666", true},
		{"12776C6B3F7D433E31153628", true},
		// XOR part.
		{"1801335819175E0E2559684D", false},
		{"7D19783863112B750F667457", true},
		{"292671376D5016491E760148", true},
		{"31197565090F29186676650F", false},
		// NOT part.
		{"1D4251425D2255311F074037", true},
		{"373B76526B19645617464F3A", false},
	};

	NodeArea* TestNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(TestNodeArea, nullptr);

	ASSERT_EQ(TestNodeArea->LoadFromFile("Resources/StandardNodesLogicalOperatorsTestData.json"), true);
	TestNodeArea->SetSaveExecutedNodes(true);

	ASSERT_EQ(TestNodeArea->GetNodeCount(), 56);
	ASSERT_EQ(TestNodeArea->GetConnectionCount(), 69);

	// First set all the nodes to check to false.
	for (const auto& NodeToModify : ExpectedNodeValues)
	{
		Node* CurrentNodeToCheck = TestNodeArea->GetNodeByID(ConvertLegacyHexID(NodeToModify.first));
		ASSERT_NE(CurrentNodeToCheck, nullptr);
		ASSERT_EQ(CurrentNodeToCheck->GetType(), "BoolVariableNode");
		BoolVariableNode* CurrentBoolVariableNode = static_cast<BoolVariableNode*>(CurrentNodeToCheck);
		CurrentBoolVariableNode->SetData(false);
		ASSERT_EQ(CurrentBoolVariableNode->GetData(), false);
	}

	ASSERT_EQ(TestNodeArea->ExecuteNodeNetwork(), true);
	ASSERT_EQ(TestNodeArea->GetLastExecutedNodes().size(), 30);

	for (const auto& NodeToCheck : ExpectedNodeValues)
	{
		Node* CurrentNodeToCheck = TestNodeArea->GetNodeByID(ConvertLegacyHexID(NodeToCheck.first));
		ASSERT_NE(CurrentNodeToCheck, nullptr);
		ASSERT_EQ(CurrentNodeToCheck->GetType(), "BoolVariableNode");
		BoolVariableNode* CurrentBoolVariableNode = static_cast<BoolVariableNode*>(CurrentNodeToCheck);
		bool BoolVariableValue = CurrentBoolVariableNode->GetData();
		ASSERT_EQ(BoolVariableValue, NodeToCheck.second);
	}

	// Now set all the nodes to check to true.
	for (const auto& NodeToModify : ExpectedNodeValues)
	{
		Node* CurrentNodeToCheck = TestNodeArea->GetNodeByID(ConvertLegacyHexID(NodeToModify.first));
		ASSERT_NE(CurrentNodeToCheck, nullptr);
		ASSERT_EQ(CurrentNodeToCheck->GetType(), "BoolVariableNode");
		BoolVariableNode* CurrentBoolVariableNode = static_cast<BoolVariableNode*>(CurrentNodeToCheck);
		CurrentBoolVariableNode->SetData(true);
		ASSERT_EQ(CurrentBoolVariableNode->GetData(), true);
	}

	// Re-execute the node network, result should be the same.
	ASSERT_EQ(TestNodeArea->ExecuteNodeNetwork(), true);
	ASSERT_EQ(TestNodeArea->GetLastExecutedNodes().size(), 30);

	for (const auto& NodeToCheck : ExpectedNodeValues)
	{
		Node* CurrentNodeToCheck = TestNodeArea->GetNodeByID(ConvertLegacyHexID(NodeToCheck.first));
		ASSERT_NE(CurrentNodeToCheck, nullptr);
		ASSERT_EQ(CurrentNodeToCheck->GetType(), "BoolVariableNode");
		BoolVariableNode* CurrentBoolVariableNode = static_cast<BoolVariableNode*>(CurrentNodeToCheck);
		bool BoolVariableValue = CurrentBoolVariableNode->GetData();
		ASSERT_EQ(BoolVariableValue, NodeToCheck.second);
	}

	NODE_SYSTEM.Clear();
}

TEST(ExecutionFlowNodesTests, LogicalOperatorsRandom)
{
	NODE_SYSTEM.Clear();

	NodeArea* TestNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(TestNodeArea, nullptr);
	TestNodeArea->SetSaveExecutedNodes(true);

	Node* BeginNode = NODE_FACTORY.CreateNode("BeginNode");
	ASSERT_NE(BeginNode, nullptr);
	TestNodeArea->AddNode(BeginNode);
	ASSERT_EQ(TestNodeArea->GetNodeCount(), 1);
	TestNodeArea->SetExecutionEntryNode(BeginNode);

	srand(RANDOM_SEED);
	for (size_t i = 0; i < RANDOM_ACTIONS_ITERATIONS; i++)
	{
		bool bFirst = TEST_TOOLS.GetRandomBoolValue();
		bool bSecond = TEST_TOOLS.GetRandomBoolValue();
		LogicalNodeOperatorType Type = TEST_TOOLS.GetRandomLogicalOperatorType();
		bool Result = TEST_TOOLS.GetResultFromLogicalOperator(Type, bFirst, bSecond);

		BoolLiteralNode* FirstBoolNode = TEST_TOOLS.CreateBoolLiteralNode(bFirst);
		ASSERT_NE(FirstBoolNode, nullptr);
		BoolLiteralNode* SecondBoolNode = TEST_TOOLS.CreateBoolLiteralNode(bSecond);
		ASSERT_NE(SecondBoolNode, nullptr);

		BaseLogicalOperatorNode* LogicalOperatorNode = TEST_TOOLS.CreateBaseLogicalOperatorNode(Type);
		ASSERT_NE(LogicalOperatorNode, nullptr);

		BoolVariableNode* ResultNode = new BoolVariableNode();
		ASSERT_NE(ResultNode, nullptr);

		TestNodeArea->AddNode(FirstBoolNode);
		TestNodeArea->AddNode(SecondBoolNode);
		TestNodeArea->AddNode(LogicalOperatorNode);
		TestNodeArea->AddNode(ResultNode);
		ASSERT_EQ(TestNodeArea->GetNodeCount(), 5);

		ASSERT_EQ(TestNodeArea->TryToConnect(FirstBoolNode, 0, LogicalOperatorNode, 1), true);
		if (Type != LogicalNodeOperatorType::NOT)
			ASSERT_EQ(TestNodeArea->TryToConnect(SecondBoolNode, 0, LogicalOperatorNode, 2), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(LogicalOperatorNode, 0, ResultNode, 0), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(LogicalOperatorNode, 1, ResultNode, 1), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(BeginNode, 0, LogicalOperatorNode, 0), true);
		ASSERT_EQ(TestNodeArea->GetConnectionCount(), Type == LogicalNodeOperatorType::NOT ? 4:5);

		ASSERT_EQ(TestNodeArea->ExecuteNodeNetwork(), true);
		ASSERT_EQ(TestNodeArea->GetLastExecutedNodes().size(), 3);

		//ASSERT_EQ(LogicalOperatorNode->GetData(), Result);
		ASSERT_EQ(ResultNode->GetData(), Result);

		TestNodeArea->Delete(FirstBoolNode);
		TestNodeArea->Delete(SecondBoolNode);
		TestNodeArea->Delete(LogicalOperatorNode);
		TestNodeArea->Delete(ResultNode);

		ASSERT_EQ(TestNodeArea->GetNodeCount(), 1);
		ASSERT_EQ(TestNodeArea->GetConnectionCount(), 0);
	}
}

TEST(ExecutionFlowNodesTests, LogicalOperators_ExecuteWithDisconnectedInputs_IsSafe)
{
	NODE_SYSTEM.Clear();

	const LogicalNodeOperatorType AllOperatorTypes[] = {
		LogicalNodeOperatorType::AND,
		LogicalNodeOperatorType::NOT,
		LogicalNodeOperatorType::OR,
		LogicalNodeOperatorType::XOR,
	};

	for (LogicalNodeOperatorType OperatorType : AllOperatorTypes)
	{
		NodeArea* TestNodeArea = NODE_SYSTEM.CreateNodeArea();
		ASSERT_NE(TestNodeArea, nullptr);

		Node* BeginNode = NODE_FACTORY.CreateNode("BeginNode");
		ASSERT_NE(BeginNode, nullptr);
		TestNodeArea->AddNode(BeginNode);
		ASSERT_TRUE(TestNodeArea->SetExecutionEntryNode(BeginNode));

		BaseLogicalOperatorNode* OperatorNode = TEST_TOOLS.CreateBaseLogicalOperatorNode(OperatorType);
		ASSERT_NE(OperatorNode, nullptr);
		TestNodeArea->AddNode(OperatorNode);

		// Wire only the execution flow, the A / B data inputs are deliberately left disconnected.
		ASSERT_TRUE(TestNodeArea->TryToConnect(BeginNode, 0, OperatorNode, 0));

		// Executing an operator with no data inputs must not crash or read out of bounds.
		ASSERT_TRUE(TestNodeArea->ExecuteNodeNetwork());

		NODE_SYSTEM.DeleteNodeArea(TestNodeArea);
	}
}

// Creates a standard node of the given type, serializes it, drops every input socket EXCEPT the EXECUTE input (index "0") then deserializes it back and try to execute it.
static void ExpectStandardNodeSurvivesMissingDataInputsOnExecute(const std::string& NodeType)
{
	Node* CurrentNode = NODE_FACTORY.CreateNode(NodeType);
	ASSERT_NE(CurrentNode, nullptr);

	Json::Value NodeJson = CurrentNode->ToJson();
	Json::Value& Inputs = NodeJson["Input"];
	const std::vector<std::string> InputKeys = Inputs.getMemberNames();
	for (size_t i = 0; i < InputKeys.size(); i++)
	{
		if (InputKeys[i] != "0")
			Inputs.removeMember(InputKeys[i]);
	}

	ASSERT_TRUE(CurrentNode->FromJson(NodeJson));

	NodeArea* TestNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_TRUE(TestNodeArea->AddNode(CurrentNode));
	ASSERT_TRUE(TestNodeArea->SetExecutionEntryNode(CurrentNode));

	TestNodeArea->ExecuteNodeNetwork();

	NODE_SYSTEM.DeleteNodeArea(TestNodeArea);
}

TEST(ExecutionFlowNodesTests, StandardNodes_LoadedWithMissingDataInputs_ExecuteWithoutCrashing)
{
	NODE_SYSTEM.Clear();

	const std::vector<std::string> NodeTypes = {
		"IntegerVariableNode", "FloatVariableNode", "BoolVariableNode",
		"Vec2VariableNode", "Vec3VariableNode", "Vec4VariableNode",
		"ArithmeticAddNode", "ArithmeticDivideNode",
		"EqualNode", "LessThanNode",
		"LogicalANDOperatorNode", "LogicalNOTOperatorNode", "LogicalXOROperatorNode",
		"BranchNode", "WhileLoopNode", "LoopNode", "SequenceNode",
	};

	for (size_t i = 0; i < NodeTypes.size(); i++)
		ExpectStandardNodeSurvivesMissingDataInputsOnExecute(NodeTypes[i]);
}

TEST(ExecutionFlowNodesTests, CompareOperatorsRandom)
{
	NODE_SYSTEM.Clear();

	NodeArea* TestNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(TestNodeArea, nullptr);
	TestNodeArea->SetSaveExecutedNodes(true);

	Node* BeginNode = NODE_FACTORY.CreateNode("BeginNode");
	ASSERT_NE(BeginNode, nullptr);
	TestNodeArea->AddNode(BeginNode);
	ASSERT_EQ(TestNodeArea->GetNodeCount(), 1);
	TestNodeArea->SetExecutionEntryNode(BeginNode);

	srand(RANDOM_SEED);
	for (size_t i = 0; i < RANDOM_ACTIONS_ITERATIONS; i++)
	{
		int First = TEST_TOOLS.GetRandomIntValue();
		int Second = TEST_TOOLS.GetRandomIntValue();
		ComparisonNodeOperatorType Type = TEST_TOOLS.GetRandomComparisonOperatorType();
		bool Result = TEST_TOOLS.GetResultFromComparisonOperator(Type, First, Second);

		IntegerLiteralNode* FirstNode = TEST_TOOLS.CreateIntegerLiteralNode(First);
		ASSERT_NE(FirstNode, nullptr);
		IntegerLiteralNode* SecondNode = TEST_TOOLS.CreateIntegerLiteralNode(Second);
		ASSERT_NE(SecondNode, nullptr);

		BaseComparisonOperatorNode* ComparisonOperatorNode = TEST_TOOLS.CreateBaseComparisonOperatorNode(Type);
		ASSERT_NE(ComparisonOperatorNode, nullptr);

		BoolVariableNode* ResultNode = TEST_TOOLS.CreateBoolVariableNode(false);
		ASSERT_NE(ResultNode, nullptr);

		TestNodeArea->AddNode(FirstNode);
		TestNodeArea->AddNode(SecondNode);
		TestNodeArea->AddNode(ComparisonOperatorNode);
		TestNodeArea->AddNode(ResultNode);
		ASSERT_EQ(TestNodeArea->GetNodeCount(), 5);

		ASSERT_EQ(TestNodeArea->TryToConnect(FirstNode, 0, ComparisonOperatorNode, 1), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(SecondNode, 0, ComparisonOperatorNode, 2), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(ComparisonOperatorNode, 0, ResultNode, 0), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(ComparisonOperatorNode, 1, ResultNode, 1), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(BeginNode, 0, ComparisonOperatorNode, 0), true);
		ASSERT_EQ(TestNodeArea->GetConnectionCount(), 5);

		ASSERT_EQ(TestNodeArea->ExecuteNodeNetwork(), true);
		ASSERT_EQ(TestNodeArea->GetLastExecutedNodes().size(), 3);

		//ASSERT_EQ(LogicalOperatorNode->GetData(), Result);
		ASSERT_EQ(ResultNode->GetData(), Result);

		TestNodeArea->Delete(FirstNode);
		TestNodeArea->Delete(SecondNode);
		TestNodeArea->Delete(ComparisonOperatorNode);
		TestNodeArea->Delete(ResultNode);

		ASSERT_EQ(TestNodeArea->GetNodeCount(), 1);
		ASSERT_EQ(TestNodeArea->GetConnectionCount(), 0);
	}

	srand(RANDOM_SEED);
	for (size_t i = 0; i < RANDOM_ACTIONS_ITERATIONS; i++)
	{
		float First = TEST_TOOLS.GetRandomFloatValue();
		float Second = TEST_TOOLS.GetRandomFloatValue();
		ComparisonNodeOperatorType Type = TEST_TOOLS.GetRandomComparisonOperatorType();
		bool Result = TEST_TOOLS.GetResultFromComparisonOperator(Type, First, Second);

		FloatLiteralNode* FirstNode = TEST_TOOLS.CreateFloatLiteralNode(First);
		ASSERT_NE(FirstNode, nullptr);
		FloatLiteralNode* SecondNode = TEST_TOOLS.CreateFloatLiteralNode(Second);
		ASSERT_NE(SecondNode, nullptr);

		BaseComparisonOperatorNode* ComparisonOperatorNode = TEST_TOOLS.CreateBaseComparisonOperatorNode(Type);
		ASSERT_NE(ComparisonOperatorNode, nullptr);

		BoolVariableNode* ResultNode = TEST_TOOLS.CreateBoolVariableNode(false);
		ASSERT_NE(ResultNode, nullptr);

		TestNodeArea->AddNode(FirstNode);
		TestNodeArea->AddNode(SecondNode);
		TestNodeArea->AddNode(ComparisonOperatorNode);
		TestNodeArea->AddNode(ResultNode);
		ASSERT_EQ(TestNodeArea->GetNodeCount(), 5);

		ASSERT_EQ(TestNodeArea->TryToConnect(FirstNode, 0, ComparisonOperatorNode, 1), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(SecondNode, 0, ComparisonOperatorNode, 2), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(ComparisonOperatorNode, 0, ResultNode, 0), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(ComparisonOperatorNode, 1, ResultNode, 1), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(BeginNode, 0, ComparisonOperatorNode, 0), true);
		ASSERT_EQ(TestNodeArea->GetConnectionCount(), 5);

		ASSERT_EQ(TestNodeArea->ExecuteNodeNetwork(), true);
		ASSERT_EQ(TestNodeArea->GetLastExecutedNodes().size(), 3);

		//ASSERT_EQ(LogicalOperatorNode->GetData(), Result);
		ASSERT_EQ(ResultNode->GetData(), Result);

		TestNodeArea->Delete(FirstNode);
		TestNodeArea->Delete(SecondNode);
		TestNodeArea->Delete(ComparisonOperatorNode);
		TestNodeArea->Delete(ResultNode);

		ASSERT_EQ(TestNodeArea->GetNodeCount(), 1);
		ASSERT_EQ(TestNodeArea->GetConnectionCount(), 0);
	}

	srand(RANDOM_SEED);
	for (size_t i = 0; i < RANDOM_ACTIONS_ITERATIONS; i++)
	{
		glm::vec2 First = TEST_TOOLS.GetRandomVec2Value();
		glm::vec2 Second = TEST_TOOLS.GetRandomVec2Value();
		ComparisonNodeOperatorType Type = TEST_TOOLS.GetRandomComparisonOperatorType();
		glm::bvec2 Result = TEST_TOOLS.GetResultFromComparisonOperator(Type, First, Second);

		Vec2LiteralNode* FirstNode = TEST_TOOLS.CreateVec2LiteralNode(First);
		ASSERT_NE(FirstNode, nullptr);
		Vec2LiteralNode* SecondNode = TEST_TOOLS.CreateVec2LiteralNode(Second);
		ASSERT_NE(SecondNode, nullptr);

		BaseComparisonOperatorNode* ComparisonOperatorNode = TEST_TOOLS.CreateBaseComparisonOperatorNode(Type);
		ASSERT_NE(ComparisonOperatorNode, nullptr);

		BoolVec2VariableNode* ResultNode = TEST_TOOLS.CreateBVec2VariableNode(glm::bvec2(false));
		ASSERT_NE(ResultNode, nullptr);

		TestNodeArea->AddNode(FirstNode);
		TestNodeArea->AddNode(SecondNode);
		TestNodeArea->AddNode(ComparisonOperatorNode);
		TestNodeArea->AddNode(ResultNode);
		ASSERT_EQ(TestNodeArea->GetNodeCount(), 5);

		ASSERT_EQ(TestNodeArea->TryToConnect(FirstNode, 0, ComparisonOperatorNode, 1), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(SecondNode, 0, ComparisonOperatorNode, 2), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(ComparisonOperatorNode, 0, ResultNode, 0), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(ComparisonOperatorNode, 1, ResultNode, 1), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(BeginNode, 0, ComparisonOperatorNode, 0), true);
		ASSERT_EQ(TestNodeArea->GetConnectionCount(), 5);

		ASSERT_EQ(TestNodeArea->ExecuteNodeNetwork(), true);
		ASSERT_EQ(TestNodeArea->GetLastExecutedNodes().size(), 3);

		//ASSERT_EQ(LogicalOperatorNode->GetData(), Result);
		ASSERT_EQ(ResultNode->GetData(), Result);

		TestNodeArea->Delete(FirstNode);
		TestNodeArea->Delete(SecondNode);
		TestNodeArea->Delete(ComparisonOperatorNode);
		TestNodeArea->Delete(ResultNode);

		ASSERT_EQ(TestNodeArea->GetNodeCount(), 1);
		ASSERT_EQ(TestNodeArea->GetConnectionCount(), 0);
	}
}

TEST(ExecutionFlowNodesTests, ArithmeticOperatorsRandom)
{
	NODE_SYSTEM.Clear();

	NodeArea* TestNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(TestNodeArea, nullptr);
	TestNodeArea->SetSaveExecutedNodes(true);

	Node* BeginNode = NODE_FACTORY.CreateNode("BeginNode");
	ASSERT_NE(BeginNode, nullptr);
	TestNodeArea->AddNode(BeginNode);
	ASSERT_EQ(TestNodeArea->GetNodeCount(), 1);
	TestNodeArea->SetExecutionEntryNode(BeginNode);

	srand(RANDOM_SEED);
	for (size_t i = 0; i < RANDOM_ACTIONS_ITERATIONS; i++)
	{
		int First = TEST_TOOLS.GetRandomIntValue();
		int Second = TEST_TOOLS.GetRandomIntValue();
		ArithmeticOperationType Type = TEST_TOOLS.GetRandomArithmeticOperatorType();
		int Result = TEST_TOOLS.GetResultFromArithmeticOperator(Type, First, Second);

		IntegerLiteralNode* FirstNode = TEST_TOOLS.CreateIntegerLiteralNode(First);
		ASSERT_NE(FirstNode, nullptr);
		IntegerLiteralNode* SecondNode = TEST_TOOLS.CreateIntegerLiteralNode(Second);
		ASSERT_NE(SecondNode, nullptr);

		BaseArithmeticOperatorNode* ArithmeticOperatorNode = TEST_TOOLS.CreateBaseArithmeticOperatorNode(Type);
		ASSERT_NE(ArithmeticOperatorNode, nullptr);

		IntegerVariableNode* ResultNode = TEST_TOOLS.CreateIntegerVariableNode(0);
		ASSERT_NE(ResultNode, nullptr);

		TestNodeArea->AddNode(FirstNode);
		TestNodeArea->AddNode(SecondNode);
		TestNodeArea->AddNode(ArithmeticOperatorNode);
		TestNodeArea->AddNode(ResultNode);
		ASSERT_EQ(TestNodeArea->GetNodeCount(), 5);

		ASSERT_EQ(TestNodeArea->TryToConnect(FirstNode, 0, ArithmeticOperatorNode, 1), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(SecondNode, 0, ArithmeticOperatorNode, 2), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(ArithmeticOperatorNode, 0, ResultNode, 0), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(ArithmeticOperatorNode, 1, ResultNode, 1), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(BeginNode, 0, ArithmeticOperatorNode, 0), true);
		ASSERT_EQ(TestNodeArea->GetConnectionCount(), 5);

		ASSERT_EQ(TestNodeArea->ExecuteNodeNetwork(), true);
		ASSERT_EQ(TestNodeArea->GetLastExecutedNodes().size(), 3);

		//ASSERT_EQ(LogicalOperatorNode->GetData(), Result);
		ASSERT_EQ(ResultNode->GetData(), Result);

		TestNodeArea->Delete(FirstNode);
		TestNodeArea->Delete(SecondNode);
		TestNodeArea->Delete(ArithmeticOperatorNode);
		TestNodeArea->Delete(ResultNode);

		ASSERT_EQ(TestNodeArea->GetNodeCount(), 1);
		ASSERT_EQ(TestNodeArea->GetConnectionCount(), 0);
	}

	srand(RANDOM_SEED);
	for (size_t i = 0; i < RANDOM_ACTIONS_ITERATIONS; i++)
	{
		float First = TEST_TOOLS.GetRandomFloatValue();
		float Second = TEST_TOOLS.GetRandomFloatValue();
		ArithmeticOperationType Type = TEST_TOOLS.GetRandomArithmeticOperatorType();
		float Result = TEST_TOOLS.GetResultFromArithmeticOperator(Type, First, Second);

		FloatLiteralNode* FirstNode = TEST_TOOLS.CreateFloatLiteralNode(First);
		ASSERT_NE(FirstNode, nullptr);
		FloatLiteralNode* SecondNode = TEST_TOOLS.CreateFloatLiteralNode(Second);
		ASSERT_NE(SecondNode, nullptr);

		BaseArithmeticOperatorNode* ArithmeticOperatorNode = TEST_TOOLS.CreateBaseArithmeticOperatorNode(Type);
		ASSERT_NE(ArithmeticOperatorNode, nullptr);

		FloatVariableNode* ResultNode = TEST_TOOLS.CreateFloatVariableNode(0);
		ASSERT_NE(ResultNode, nullptr);

		TestNodeArea->AddNode(FirstNode);
		TestNodeArea->AddNode(SecondNode);
		TestNodeArea->AddNode(ArithmeticOperatorNode);
		TestNodeArea->AddNode(ResultNode);
		ASSERT_EQ(TestNodeArea->GetNodeCount(), 5);

		ASSERT_EQ(TestNodeArea->TryToConnect(FirstNode, 0, ArithmeticOperatorNode, 1), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(SecondNode, 0, ArithmeticOperatorNode, 2), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(ArithmeticOperatorNode, 0, ResultNode, 0), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(ArithmeticOperatorNode, 1, ResultNode, 1), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(BeginNode, 0, ArithmeticOperatorNode, 0), true);
		ASSERT_EQ(TestNodeArea->GetConnectionCount(), 5);

		ASSERT_EQ(TestNodeArea->ExecuteNodeNetwork(), true);
		ASSERT_EQ(TestNodeArea->GetLastExecutedNodes().size(), 3);

		//ASSERT_EQ(LogicalOperatorNode->GetData(), Result);
		ASSERT_EQ(ResultNode->GetData(), Result);

		TestNodeArea->Delete(FirstNode);
		TestNodeArea->Delete(SecondNode);
		TestNodeArea->Delete(ArithmeticOperatorNode);
		TestNodeArea->Delete(ResultNode);

		ASSERT_EQ(TestNodeArea->GetNodeCount(), 1);
		ASSERT_EQ(TestNodeArea->GetConnectionCount(), 0);
	}

	srand(RANDOM_SEED);
	for (size_t i = 0; i < RANDOM_ACTIONS_ITERATIONS; i++)
	{
		glm::vec2 First = TEST_TOOLS.GetRandomVec2Value();
		glm::vec2 Second = TEST_TOOLS.GetRandomVec2Value();
		ArithmeticOperationType Type = TEST_TOOLS.GetRandomArithmeticOperatorType();
		if (Type == ArithmeticOperationType::POWER || Type == ArithmeticOperationType::MODULUS)
		{
			// Modus and Power operators currently are not supported for vec2.
			continue;
		}
		glm::vec2 Result = TEST_TOOLS.GetResultFromArithmeticOperator(Type, First, Second);

		Vec2LiteralNode* FirstNode = TEST_TOOLS.CreateVec2LiteralNode(First);
		ASSERT_NE(FirstNode, nullptr);
		Vec2LiteralNode* SecondNode = TEST_TOOLS.CreateVec2LiteralNode(Second);
		ASSERT_NE(SecondNode, nullptr);

		BaseArithmeticOperatorNode* ArithmeticOperatorNode = TEST_TOOLS.CreateBaseArithmeticOperatorNode(Type);
		ASSERT_NE(ArithmeticOperatorNode, nullptr);

		Vec2VariableNode* ResultNode = TEST_TOOLS.CreateVec2VariableNode(glm::vec2(0.0f));
		ASSERT_NE(ResultNode, nullptr);

		TestNodeArea->AddNode(FirstNode);
		TestNodeArea->AddNode(SecondNode);
		TestNodeArea->AddNode(ArithmeticOperatorNode);
		TestNodeArea->AddNode(ResultNode);
		ASSERT_EQ(TestNodeArea->GetNodeCount(), 5);

		ASSERT_EQ(TestNodeArea->TryToConnect(FirstNode, 0, ArithmeticOperatorNode, 1), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(SecondNode, 0, ArithmeticOperatorNode, 2), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(ArithmeticOperatorNode, 0, ResultNode, 0), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(ArithmeticOperatorNode, 1, ResultNode, 1), true);
		ASSERT_EQ(TestNodeArea->TryToConnect(BeginNode, 0, ArithmeticOperatorNode, 0), true);
		ASSERT_EQ(TestNodeArea->GetConnectionCount(), 5);

		ASSERT_EQ(TestNodeArea->ExecuteNodeNetwork(), true);
		ASSERT_EQ(TestNodeArea->GetLastExecutedNodes().size(), 3);

		//ASSERT_EQ(LogicalOperatorNode->GetData(), Result);
		ASSERT_EQ(ResultNode->GetData(), Result);

		TestNodeArea->Delete(FirstNode);
		TestNodeArea->Delete(SecondNode);
		TestNodeArea->Delete(ArithmeticOperatorNode);
		TestNodeArea->Delete(ResultNode);

		ASSERT_EQ(TestNodeArea->GetNodeCount(), 1);
		ASSERT_EQ(TestNodeArea->GetConnectionCount(), 0);
	}
}

TEST(ExecutionFlowNodesTests, ControlFlow)
{
	NODE_SYSTEM.Clear();

	NodeArea* TestNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(TestNodeArea, nullptr);

	ASSERT_EQ(TestNodeArea->LoadFromFile("Resources/StandardNodesControlFlowTestData.json"), true);
	TestNodeArea->SetSaveExecutedNodes(true);

	ASSERT_EQ(TestNodeArea->GetNodeCount(), 25);
	ASSERT_EQ(TestNodeArea->GetConnectionCount(), 38);
	ASSERT_EQ(TestNodeArea->GetGroupCommentCount(), 0);
	ASSERT_EQ(TestNodeArea->GetRerouteConnectionCount(), 7);

	// Checking all values before execution.
	Node* CurrentNodeToCheck = TestNodeArea->GetNodeByID(ConvertLegacyHexID("01346F1E415A11087D3C2B54"));
	ASSERT_NE(CurrentNodeToCheck, nullptr);
	ASSERT_EQ(CurrentNodeToCheck->GetType(), "IntegerVariableNode");
	IntegerVariableNode* CurrentIntegerVariableNode = static_cast<IntegerVariableNode*>(CurrentNodeToCheck);
	int IntegerVariableValue = CurrentIntegerVariableNode->GetData();
	ASSERT_EQ(IntegerVariableValue, 0);

	CurrentNodeToCheck = TestNodeArea->GetNodeByID(ConvertLegacyHexID("42342D5A04082E7864505104"));
	ASSERT_NE(CurrentNodeToCheck, nullptr);
	ASSERT_EQ(CurrentNodeToCheck->GetType(), "IntegerVariableNode");
	CurrentIntegerVariableNode = static_cast<IntegerVariableNode*>(CurrentNodeToCheck);
	IntegerVariableValue = CurrentIntegerVariableNode->GetData();
	ASSERT_EQ(IntegerVariableValue, 0);

	CurrentNodeToCheck = TestNodeArea->GetNodeByID(ConvertLegacyHexID("146417590D0A1B7C12085A1B"));
	ASSERT_NE(CurrentNodeToCheck, nullptr);
	ASSERT_EQ(CurrentNodeToCheck->GetType(), "FloatVariableNode");
	FloatVariableNode* CurrentFloatVariableNode = static_cast<FloatVariableNode*>(CurrentNodeToCheck);
	float FloatVariableValue = CurrentFloatVariableNode->GetData();
	ASSERT_EQ(FloatVariableValue, 1000.0f);

	CurrentNodeToCheck = TestNodeArea->GetNodeByID(ConvertLegacyHexID("7D07343C414B192B543A575D"));
	ASSERT_NE(CurrentNodeToCheck, nullptr);
	ASSERT_EQ(CurrentNodeToCheck->GetType(), "IntegerVariableNode");
	CurrentIntegerVariableNode = static_cast<IntegerVariableNode*>(CurrentNodeToCheck);
	IntegerVariableValue = CurrentIntegerVariableNode->GetData();
	ASSERT_EQ(IntegerVariableValue, 0);

	CurrentNodeToCheck = TestNodeArea->GetNodeByID(ConvertLegacyHexID("563A457101403D1361667231"));
	ASSERT_NE(CurrentNodeToCheck, nullptr);
	ASSERT_EQ(CurrentNodeToCheck->GetType(), "BoolVariableNode");
	BoolVariableNode* CurrentBoolVariableNode = static_cast<BoolVariableNode*>(CurrentNodeToCheck);
	bool bVariableValue = CurrentBoolVariableNode->GetData();
	ASSERT_EQ(bVariableValue, false);

	ASSERT_EQ(TestNodeArea->ExecuteNodeNetwork(), true);
	ASSERT_EQ(TestNodeArea->GetLastExecutedNodes().size(), 68);

	// Checking all values after execution.
	CurrentNodeToCheck = TestNodeArea->GetNodeByID(ConvertLegacyHexID("01346F1E415A11087D3C2B54"));
	ASSERT_NE(CurrentNodeToCheck, nullptr);
	ASSERT_EQ(CurrentNodeToCheck->GetType(), "IntegerVariableNode");
	CurrentIntegerVariableNode = static_cast<IntegerVariableNode*>(CurrentNodeToCheck);
	IntegerVariableValue = CurrentIntegerVariableNode->GetData();
	ASSERT_EQ(IntegerVariableValue, 9);

	CurrentNodeToCheck = TestNodeArea->GetNodeByID(ConvertLegacyHexID("42342D5A04082E7864505104"));
	ASSERT_NE(CurrentNodeToCheck, nullptr);
	ASSERT_EQ(CurrentNodeToCheck->GetType(), "IntegerVariableNode");
	CurrentIntegerVariableNode = static_cast<IntegerVariableNode*>(CurrentNodeToCheck);
	IntegerVariableValue = CurrentIntegerVariableNode->GetData();
	ASSERT_EQ(IntegerVariableValue, 45);

	CurrentNodeToCheck = TestNodeArea->GetNodeByID(ConvertLegacyHexID("146417590D0A1B7C12085A1B"));
	ASSERT_NE(CurrentNodeToCheck, nullptr);
	ASSERT_EQ(CurrentNodeToCheck->GetType(), "FloatVariableNode");
	CurrentFloatVariableNode = static_cast<FloatVariableNode*>(CurrentNodeToCheck);
	FloatVariableValue = CurrentFloatVariableNode->GetData();
	ASSERT_EQ(FloatVariableValue, 1.0f);

	CurrentNodeToCheck = TestNodeArea->GetNodeByID(ConvertLegacyHexID("7D07343C414B192B543A575D"));
	ASSERT_NE(CurrentNodeToCheck, nullptr);
	ASSERT_EQ(CurrentNodeToCheck->GetType(), "IntegerVariableNode");
	CurrentIntegerVariableNode = static_cast<IntegerVariableNode*>(CurrentNodeToCheck);
	IntegerVariableValue = CurrentIntegerVariableNode->GetData();
	ASSERT_EQ(IntegerVariableValue, 3);

	CurrentNodeToCheck = TestNodeArea->GetNodeByID(ConvertLegacyHexID("563A457101403D1361667231"));
	ASSERT_NE(CurrentNodeToCheck, nullptr);
	ASSERT_EQ(CurrentNodeToCheck->GetType(), "BoolVariableNode");
	CurrentBoolVariableNode = static_cast<BoolVariableNode*>(CurrentNodeToCheck);
	bVariableValue = CurrentBoolVariableNode->GetData();
	ASSERT_EQ(bVariableValue, true);

	NODE_SYSTEM.Clear();
}

TEST(ExecutionFlowNodesTests, SavingLoading_RandomArithmetic_Calculation)
{
	NODE_SYSTEM.Clear();

	srand(RANDOM_SEED);

	for (int i = 0; i < RANDOM_ACTIONS_ITERATIONS / 20; i++)
	{
		NodeArea* TestNodeArea = NODE_SYSTEM.CreateNodeArea();
		ASSERT_NE(TestNodeArea, nullptr);
		FEUUID NodeAreaID = TestNodeArea->GetID();
		TestNodeArea->SetSaveExecutedNodes(true);

		Node* BeginNode = NODE_FACTORY.CreateNode("BeginNode");
		ASSERT_NE(BeginNode, nullptr);
		TestNodeArea->AddNode(BeginNode);
		TestNodeArea->SetExecutionEntryNode(BeginNode);

		// Create first two int literal nodes with random values.
		int FirstValue = TEST_TOOLS.GetRandomIntValue();
		IntegerLiteralNode* FirstIntegerLiteralNode = TEST_TOOLS.CreateIntegerLiteralNode(FirstValue);
		TestNodeArea->AddNode(FirstIntegerLiteralNode);

		int SecondValue = TEST_TOOLS.GetRandomIntValue();
		IntegerLiteralNode* SecondIntegerLiteralNode = TEST_TOOLS.CreateIntegerLiteralNode(SecondValue);
		TestNodeArea->AddNode(SecondIntegerLiteralNode);

		Node* CurrentFirstInputNode = nullptr;
		Node* CurrentSecondInputNode = nullptr;

		BaseArithmeticOperatorNode* PreviousArithmeticOperatorNode = nullptr;
		BaseArithmeticOperatorNode* CurrentArithmeticOperatorNode = nullptr;

		IntegerVariableNode* PreviousResultNode = nullptr;
		IntegerVariableNode* CurrentResultNode = nullptr;

		int IterationCount = 0;
		while (true)
		{
			// We should have at least one operation node.
			if (IterationCount > 0)
			{
				// With 5% chance we will stop generating.
				if (rand() % 100 > 95)
					break;
			}

			ArithmeticOperationType Type = TEST_TOOLS.GetRandomArithmeticOperatorType();
			// Skipping these operators for int.
			if (Type == ArithmeticOperationType::POWER || Type == ArithmeticOperationType::MODULUS)
				continue;

			BaseArithmeticOperatorNode* ArithmeticOperatorNode = TEST_TOOLS.CreateBaseArithmeticOperatorNode(Type);
			TestNodeArea->AddNode(ArithmeticOperatorNode);
			PreviousArithmeticOperatorNode = CurrentArithmeticOperatorNode;
			CurrentArithmeticOperatorNode = ArithmeticOperatorNode;

			if (IterationCount == 0)
			{
				CurrentFirstInputNode = FirstIntegerLiteralNode;
				CurrentSecondInputNode = SecondIntegerLiteralNode;
			}
			else
			{
				CurrentFirstInputNode = CurrentResultNode;

				int RandomValue = TEST_TOOLS.GetRandomIntValue();
				CurrentSecondInputNode = TEST_TOOLS.CreateIntegerLiteralNode(RandomValue);
				TestNodeArea->AddNode(CurrentSecondInputNode);
			}

			IntegerVariableNode* ResultNode = TEST_TOOLS.CreateIntegerVariableNode(0);
			TestNodeArea->AddNode(ResultNode);
			PreviousResultNode = CurrentResultNode;
			CurrentResultNode = ResultNode;

			if (IterationCount == 0)
			{
				ASSERT_EQ(TestNodeArea->TryToConnect(CurrentFirstInputNode, 0, ArithmeticOperatorNode, 1), true);
			}
			else
			{
				ASSERT_EQ(TestNodeArea->TryToConnect(CurrentFirstInputNode, 1, ArithmeticOperatorNode, 1), true);
			}

			ASSERT_EQ(TestNodeArea->TryToConnect(CurrentSecondInputNode, 0, ArithmeticOperatorNode, 2), true);
			ASSERT_EQ(TestNodeArea->TryToConnect(ArithmeticOperatorNode, 0, ResultNode, 0), true);
			ASSERT_EQ(TestNodeArea->TryToConnect(ArithmeticOperatorNode, 1, ResultNode, 1), true);

			if (IterationCount == 0)
			{
				ASSERT_EQ(TestNodeArea->TryToConnect(BeginNode, 0, ArithmeticOperatorNode, 0), true);
			}
			else
			{
				ASSERT_EQ(TestNodeArea->TryToConnect(PreviousResultNode, 0, ArithmeticOperatorNode, 0), true);
			}

			IterationCount++;
		}

		TestNodeArea->ExecuteNodeNetwork();
		FEUUID FinalResultNodeID = CurrentResultNode->GetID();
		int FinalResultValue = CurrentResultNode->GetData();
		size_t ExecutedNodesCount = TestNodeArea->GetLastExecutedNodes().size();

		// Now we will save the node area and load it again to check if we get the same result.
		// We will start with bacis checks.
		EXPECT_TRUE(TEST_TOOLS.VerifyNodeAreaSaveLoadCycle_BasicChecks(TestNodeArea));

		// VerifyNodeAreaSaveLoadCycle_BasicChecks already saved node area to "TemporaryNodeArea.json".
		TestNodeArea = NODE_SYSTEM.GetNodeAreaByID(NodeAreaID);
		NODE_SYSTEM.DeleteNodeArea(TestNodeArea);

		TestNodeArea = NODE_SYSTEM.CreateNodeArea();
		EXPECT_TRUE(TestNodeArea->LoadFromFile("TemporaryNodeArea.json"));
		TestNodeArea->SetSaveExecutedNodes(true);

		Node* LoadedFinalResultNode = TestNodeArea->GetNodeByID(FinalResultNodeID);
		ASSERT_NE(LoadedFinalResultNode, nullptr);
		IntegerVariableNode* CastedLoadedFinalResultNode = reinterpret_cast<IntegerVariableNode*>(LoadedFinalResultNode);
		CastedLoadedFinalResultNode->SetData(-INT_MAX);

		TestNodeArea->ExecuteNodeNetwork();
		int LoadedFinalResultValue = CastedLoadedFinalResultNode->GetData();
		ASSERT_EQ(FinalResultValue, LoadedFinalResultValue);

		size_t LoadedExecutedNodesCount = TestNodeArea->GetLastExecutedNodes().size();
		ASSERT_EQ(ExecutedNodesCount, LoadedExecutedNodesCount);
	}
}

TEST(ExecutionFlowNodesTests, DeleteSocket_OnUndeletableStandardNodeSocket_IsRejected_AndCopyStaysSafe)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();

	// Every structural socket of a standard node must reject user deletion,
	// and the socket vectors must stay intact.
	auto ExpectAllSocketsUndeletable = [](Node* TestNode)
	{
		ASSERT_NE(TestNode, nullptr);
		const size_t InputCountBefore  = TestNode->GetInputSocketCount();
		const size_t OutputCountBefore = TestNode->GetOutputSocketCount();

		for (size_t Index = 0; Index < InputCountBefore; ++Index)
			EXPECT_FALSE(TestNode->DeleteSocket(TestNode->GetSocketByIndex(Index, NodeSocket::SocketFlow::Input)));

		for (size_t Index = 0; Index < OutputCountBefore; ++Index)
			EXPECT_FALSE(TestNode->DeleteSocket(TestNode->GetSocketByIndex(Index, NodeSocket::SocketFlow::Output)));

		EXPECT_EQ(TestNode->GetInputSocketCount(),  InputCountBefore);
		EXPECT_EQ(TestNode->GetOutputSocketCount(), OutputCountBefore);
	};

	// Variable nodes lock their structural sockets.
	FloatVariableNode* Variable = new FloatVariableNode();
	ASSERT_TRUE(Area->AddNode(Variable));
	ASSERT_GE(Variable->GetOutputSocketCount(), 2);
	ExpectAllSocketsUndeletable(Variable);

	// Control-flow nodes.
	LoopNode* Loop = new LoopNode();
	ASSERT_TRUE(Area->AddNode(Loop));
	ExpectAllSocketsUndeletable(Loop);

	WhileLoopNode* While = new WhileLoopNode();
	ASSERT_TRUE(Area->AddNode(While));
	ExpectAllSocketsUndeletable(While);

	BranchNode* Branch = new BranchNode();
	ASSERT_TRUE(Area->AddNode(Branch));
	ExpectAllSocketsUndeletable(Branch);

	// Operator nodes (sockets are locked in the operator base constructors).
	ArithmeticAddNode* Arithmetic = new ArithmeticAddNode();
	ASSERT_TRUE(Area->AddNode(Arithmetic));
	ExpectAllSocketsUndeletable(Arithmetic);

	EqualNode* Comparison = new EqualNode();
	ASSERT_TRUE(Area->AddNode(Comparison));
	ExpectAllSocketsUndeletable(Comparison);

	LogicalANDOperatorNode* Logical = new LogicalANDOperatorNode();
	ASSERT_TRUE(Area->AddNode(Logical));
	ExpectAllSocketsUndeletable(Logical);

	// A copied standard node keeps the same undeletable structural sockets.
	Node* Copy = NODE_FACTORY.CopyNode("FloatVariableNode", *Variable);
	ASSERT_NE(Copy, nullptr);
	EXPECT_TRUE(Area->AddNode(Copy));
	ExpectAllSocketsUndeletable(Copy);

	NODE_SYSTEM.DeleteNodeArea(Area);
	NODE_SYSTEM.Clear();
}

TEST(ExecutionFlowNodesTests, DeleteSocket_OnAllVariableNodesAndSequence_IsRejected)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(Area, nullptr);

	auto ExpectAllSocketsUndeletable = [](Node* TestNode)
	{
		ASSERT_NE(TestNode, nullptr);
		const size_t InputCountBefore  = TestNode->GetInputSocketCount();
		const size_t OutputCountBefore = TestNode->GetOutputSocketCount();

		for (size_t Index = 0; Index < InputCountBefore; ++Index)
			EXPECT_FALSE(TestNode->DeleteSocket(TestNode->GetSocketByIndex(Index, NodeSocket::SocketFlow::Input)));

		for (size_t Index = 0; Index < OutputCountBefore; ++Index)
			EXPECT_FALSE(TestNode->DeleteSocket(TestNode->GetSocketByIndex(Index, NodeSocket::SocketFlow::Output)));

		EXPECT_EQ(TestNode->GetInputSocketCount(),  InputCountBefore);
		EXPECT_EQ(TestNode->GetOutputSocketCount(), OutputCountBefore);
	};

	const char* VariableTypes[] = {
		"BoolVariableNode", "IntegerVariableNode",
		"Vec2VariableNode", "Vec3VariableNode", "Vec4VariableNode",
		"BoolVec2VariableNode", "BoolVec3VariableNode", "BoolVec4VariableNode"
	};

	for (const char* TypeName : VariableTypes)
	{
		Node* Variable = NODE_FACTORY.CreateNode(TypeName);
		ASSERT_NE(Variable, nullptr) << TypeName;
		ASSERT_TRUE(Area->AddNode(Variable)) << TypeName;
		ASSERT_EQ(Variable->GetInputSocketCount(), 2) << TypeName;
		ExpectAllSocketsUndeletable(Variable);
	}

	// SequenceNode: the EXECUTE input is locked.
	SequenceNode* Sequence = new SequenceNode();
	ASSERT_TRUE(Area->AddNode(Sequence));
	EXPECT_FALSE(Sequence->DeleteSocket(Sequence->GetSocketIDByIndex(0, NodeSocket::SocketFlow::Input)));
	EXPECT_EQ(Sequence->GetInputSocketCount(), 1);

	// The first sequence output is locked, extra ones stay user-deletable by design.
	const size_t SequenceOutputsBefore = Sequence->GetOutputSocketCount();
	EXPECT_FALSE(Sequence->DeleteSocket(Sequence->GetSocketIDByIndex(0, NodeSocket::SocketFlow::Output)));
	EXPECT_TRUE(Sequence->DeleteSocket(Sequence->GetSocketIDByIndex(1, NodeSocket::SocketFlow::Output)));
	EXPECT_EQ(Sequence->GetOutputSocketCount(), SequenceOutputsBefore - 1);

	NODE_SYSTEM.Clear();
}

TEST(ExecutionFlowNodesTests, IntegerDivide_IntMinByNegativeOne_SaturatesWithoutCrashing)
{
	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);

	IntegerLiteralNode* IntegerA = new IntegerLiteralNode();
	IntegerA->SetData(INT_MIN);
	IntegerLiteralNode* IntegerB = new IntegerLiteralNode();
	IntegerB->SetData(-1);
	ArithmeticDivideNode* DivideNode = new ArithmeticDivideNode();
	ASSERT_TRUE(LocalNodeArea->AddNode(IntegerA));
	ASSERT_TRUE(LocalNodeArea->AddNode(IntegerB));
	ASSERT_TRUE(LocalNodeArea->AddNode(DivideNode));

	ASSERT_TRUE(LocalNodeArea->TryToConnect(IntegerA, 0, DivideNode, 1));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(IntegerB, 0, DivideNode, 2));
	ASSERT_TRUE(LocalNodeArea->SetExecutionEntryNode(DivideNode));
	LocalNodeArea->ExecuteNodeNetwork();

	NodeSocket* ResultSocket = DivideNode->GetSocketByIndex(1, NodeSocket::SocketFlow::Output);
	ASSERT_NE(ResultSocket, nullptr);
	int Result = *reinterpret_cast<int*>(ResultSocket->GetData());
	EXPECT_EQ(Result, INT_MAX);

	NODE_SYSTEM.Clear();
}

TEST(ExecutionFlowNodesTests, IntegerModulus_IntMinByNegativeOne_ReturnsZeroWithoutCrashing)
{
	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);

	IntegerLiteralNode* IntegerA = new IntegerLiteralNode();
	IntegerA->SetData(INT_MIN);
	IntegerLiteralNode* IntegerB = new IntegerLiteralNode();
	IntegerB->SetData(-1);
	ArithmeticModulusNode* ModulusNode = new ArithmeticModulusNode();
	ASSERT_TRUE(LocalNodeArea->AddNode(IntegerA));
	ASSERT_TRUE(LocalNodeArea->AddNode(IntegerB));
	ASSERT_TRUE(LocalNodeArea->AddNode(ModulusNode));

	ASSERT_TRUE(LocalNodeArea->TryToConnect(IntegerA, 0, ModulusNode, 1));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(IntegerB, 0, ModulusNode, 2));
	ASSERT_TRUE(LocalNodeArea->SetExecutionEntryNode(ModulusNode));
	LocalNodeArea->ExecuteNodeNetwork();

	NodeSocket* ResultSocket = ModulusNode->GetSocketByIndex(1, NodeSocket::SocketFlow::Output);
	ASSERT_NE(ResultSocket, nullptr);
	int Result = *reinterpret_cast<int*>(ResultSocket->GetData());
	EXPECT_EQ(Result, 0);

	NODE_SYSTEM.Clear();
}

// Same rule as for INT_MIN / -1 and for power: a result that does not fit an int is saturated.
TEST(ExecutionFlowNodesTests, IntegerAddSubtractMultiply_ResultOutOfIntRange_Saturates)
{
	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);

	auto Calculate = [LocalNodeArea](BaseArithmeticOperatorNode* OperatorNode, const int A, const int B, int& Result) -> bool {
		IntegerLiteralNode* IntegerA = new IntegerLiteralNode();
		IntegerA->SetData(A);
		IntegerLiteralNode* IntegerB = new IntegerLiteralNode();
		IntegerB->SetData(B);
		if (!LocalNodeArea->AddNode(IntegerA) || !LocalNodeArea->AddNode(IntegerB) || !LocalNodeArea->AddNode(OperatorNode))
			return false;

		if (!LocalNodeArea->TryToConnect(IntegerA, 0, OperatorNode, 1) || !LocalNodeArea->TryToConnect(IntegerB, 0, OperatorNode, 2))
			return false;

		if (!LocalNodeArea->SetExecutionEntryNode(OperatorNode) || !LocalNodeArea->ExecuteNodeNetwork())
			return false;

		NodeSocket* ResultSocket = OperatorNode->GetSocketByIndex(1, NodeSocket::SocketFlow::Output);
		if (ResultSocket == nullptr || ResultSocket->GetData() == nullptr)
			return false;

		Result = *reinterpret_cast<int*>(ResultSocket->GetData());
		return true;
	};

	int Result = 0;

	// Out of the range at the upper and at the lower end.
	ASSERT_TRUE(Calculate(new ArithmeticAddNode(), INT_MAX, 1, Result));
	EXPECT_EQ(Result, INT_MAX);
	ASSERT_TRUE(Calculate(new ArithmeticAddNode(), INT_MIN, -1, Result));
	EXPECT_EQ(Result, INT_MIN);
	ASSERT_TRUE(Calculate(new ArithmeticSubtractNode(), INT_MIN, 1, Result));
	EXPECT_EQ(Result, INT_MIN);
	ASSERT_TRUE(Calculate(new ArithmeticSubtractNode(), INT_MAX, -1, Result));
	EXPECT_EQ(Result, INT_MAX);
	ASSERT_TRUE(Calculate(new ArithmeticMultiplyNode(), INT_MAX, 2, Result));
	EXPECT_EQ(Result, INT_MAX);
	ASSERT_TRUE(Calculate(new ArithmeticMultiplyNode(), INT_MAX, -2, Result));
	EXPECT_EQ(Result, INT_MIN);

	// Results that fit an int are not changed, also exactly at the limits.
	ASSERT_TRUE(Calculate(new ArithmeticAddNode(), INT_MAX - 1, 1, Result));
	EXPECT_EQ(Result, INT_MAX);
	ASSERT_TRUE(Calculate(new ArithmeticSubtractNode(), INT_MIN + 1, 1, Result));
	EXPECT_EQ(Result, INT_MIN);
	ASSERT_TRUE(Calculate(new ArithmeticSubtractNode(), -5, 3, Result));
	EXPECT_EQ(Result, -8);
	ASSERT_TRUE(Calculate(new ArithmeticMultiplyNode(), -6, 7, Result));
	EXPECT_EQ(Result, -42);

	NODE_SYSTEM.Clear();
}

// A zero component of the divisor keeps the component of A, as a zero divisor does for int and float.
TEST(ExecutionFlowNodesTests, VectorDivide_ZeroComponentInDivisor_KeepsComponentOfDividend)
{
	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);

	auto Calculate = [LocalNodeArea](Node* NodeA, Node* NodeB) -> void* {
		ArithmeticDivideNode* DivideNode = new ArithmeticDivideNode();
		if (!LocalNodeArea->AddNode(NodeA) || !LocalNodeArea->AddNode(NodeB) || !LocalNodeArea->AddNode(DivideNode))
			return nullptr;

		if (!LocalNodeArea->TryToConnect(NodeA, 0, DivideNode, 1) || !LocalNodeArea->TryToConnect(NodeB, 0, DivideNode, 2))
			return nullptr;

		if (!LocalNodeArea->SetExecutionEntryNode(DivideNode) || !LocalNodeArea->ExecuteNodeNetwork())
			return nullptr;

		NodeSocket* ResultSocket = DivideNode->GetSocketByIndex(1, NodeSocket::SocketFlow::Output);
		return ResultSocket != nullptr ? ResultSocket->GetData() : nullptr;
	};

	Vec2LiteralNode* Vec2A = new Vec2LiteralNode();
	Vec2A->SetData(glm::vec2(6.0f, 5.0f));
	Vec2LiteralNode* Vec2B = new Vec2LiteralNode();
	Vec2B->SetData(glm::vec2(2.0f, 0.0f));
	void* Vec2Data = Calculate(Vec2A, Vec2B);
	ASSERT_NE(Vec2Data, nullptr);
	const glm::vec2 Vec2Result = *reinterpret_cast<glm::vec2*>(Vec2Data);
	EXPECT_EQ(Vec2Result, glm::vec2(3.0f, 5.0f));

	Vec3LiteralNode* Vec3A = new Vec3LiteralNode();
	Vec3A->SetData(glm::vec3(8.0f, 7.0f, 9.0f));
	Vec3LiteralNode* Vec3B = new Vec3LiteralNode();
	Vec3B->SetData(glm::vec3(2.0f, 0.0f, 3.0f));
	void* Vec3Data = Calculate(Vec3A, Vec3B);
	ASSERT_NE(Vec3Data, nullptr);
	const glm::vec3 Vec3Result = *reinterpret_cast<glm::vec3*>(Vec3Data);
	EXPECT_EQ(Vec3Result, glm::vec3(4.0f, 7.0f, 3.0f));

	// Zero divided by zero is not NaN either.
	Vec4LiteralNode* Vec4A = new Vec4LiteralNode();
	Vec4A->SetData(glm::vec4(0.0f, 8.0f, 9.0f, -4.0f));
	Vec4LiteralNode* Vec4B = new Vec4LiteralNode();
	Vec4B->SetData(glm::vec4(0.0f, 2.0f, -3.0f, 0.0f));
	void* Vec4Data = Calculate(Vec4A, Vec4B);
	ASSERT_NE(Vec4Data, nullptr);
	const glm::vec4 Vec4Result = *reinterpret_cast<glm::vec4*>(Vec4Data);
	EXPECT_EQ(Vec4Result, glm::vec4(0.0f, 4.0f, -3.0f, -4.0f));

	// A divisor with all components zero keeps the whole vector, as before.
	Vec2LiteralNode* Vec2C = new Vec2LiteralNode();
	Vec2C->SetData(glm::vec2(6.0f, 5.0f));
	Vec2LiteralNode* Vec2Zero = new Vec2LiteralNode();
	Vec2Zero->SetData(glm::vec2(0.0f));
	void* Vec2ZeroData = Calculate(Vec2C, Vec2Zero);
	ASSERT_NE(Vec2ZeroData, nullptr);
	EXPECT_EQ(*reinterpret_cast<glm::vec2*>(Vec2ZeroData), glm::vec2(6.0f, 5.0f));

	NODE_SYSTEM.Clear();
}

TEST(ExecutionFlowNodesTests, ArithmeticChain_DownstreamOperatorInheritsUpstreamActiveType)
{
	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);

	FloatLiteralNode* FloatA = new FloatLiteralNode();
	FloatA->SetData(2.0f);
	FloatLiteralNode* FloatB = new FloatLiteralNode();
	FloatB->SetData(3.0f);
	ArithmeticMultiplyNode* MultiplyNode = new ArithmeticMultiplyNode();
	ArithmeticAddNode* AdditionNode = new ArithmeticAddNode();
	ASSERT_TRUE(LocalNodeArea->AddNode(FloatA));
	ASSERT_TRUE(LocalNodeArea->AddNode(FloatB));
	ASSERT_TRUE(LocalNodeArea->AddNode(MultiplyNode));
	ASSERT_TRUE(LocalNodeArea->AddNode(AdditionNode));

	ASSERT_TRUE(LocalNodeArea->TryToConnect(FloatA, 0, MultiplyNode, 1));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(FloatB, 0, MultiplyNode, 2));
	// Multiply's Result feeds Addition's A input, and its execution drives Addition.
	ASSERT_TRUE(LocalNodeArea->TryToConnect(MultiplyNode, 1, AdditionNode, 1));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(MultiplyNode, 0, AdditionNode, 0));

	// Both operators resolve to FLOAT.
	EXPECT_EQ(MultiplyNode->GetActiveINDataType(), "FLOAT");
	EXPECT_EQ(AdditionNode->GetActiveINDataType(), "FLOAT");

	ASSERT_TRUE(LocalNodeArea->SetExecutionEntryNode(MultiplyNode));
	LocalNodeArea->ExecuteNodeNetwork();

	// Multiply = 2 * 3 = 6; Addition reads that 6.0 as a float (B disconnected = 0) = 6.0.
	NodeSocket* AdditionResultSocket = AdditionNode->GetSocketByIndex(1, NodeSocket::SocketFlow::Output);
	ASSERT_NE(AdditionResultSocket, nullptr);
	float AdditionResult = *reinterpret_cast<float*>(AdditionResultSocket->GetData());
	EXPECT_FLOAT_EQ(AdditionResult, 6.0f);

	NODE_SYSTEM.Clear();
}

TEST(ExecutionFlowNodesTests, VectorModulus_ComputesComponentWiseRemainder)
{
	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);

	Vec2LiteralNode* FirstVector = new Vec2LiteralNode();
	FirstVector->SetData(glm::vec2(7.0f, 5.0f));
	Vec2LiteralNode* SecondVector = new Vec2LiteralNode();
	SecondVector->SetData(glm::vec2(3.0f, 2.0f));
	ArithmeticModulusNode* ModulusNode = new ArithmeticModulusNode();
	ASSERT_TRUE(LocalNodeArea->AddNode(FirstVector));
	ASSERT_TRUE(LocalNodeArea->AddNode(SecondVector));
	ASSERT_TRUE(LocalNodeArea->AddNode(ModulusNode));

	ASSERT_TRUE(LocalNodeArea->TryToConnect(FirstVector, 0, ModulusNode, 1));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(SecondVector, 0, ModulusNode, 2));
	ASSERT_EQ(ModulusNode->GetActiveINDataType(), "VEC2");

	ASSERT_TRUE(LocalNodeArea->SetExecutionEntryNode(ModulusNode));
	LocalNodeArea->ExecuteNodeNetwork();

	NodeSocket* ResultSocket = ModulusNode->GetSocketByIndex(1, NodeSocket::SocketFlow::Output);
	ASSERT_NE(ResultSocket, nullptr);
	glm::vec2 Result = *reinterpret_cast<glm::vec2*>(ResultSocket->GetData());

	// 7 mod 3 = 1, 5 mod 2 = 1.
	EXPECT_FLOAT_EQ(Result.x, 1.0f);
	EXPECT_FLOAT_EQ(Result.y, 1.0f);

	NODE_SYSTEM.Clear();
}

TEST(ExecutionFlowNodesTests, BranchNode_ConditionRejectsVectorComparison_AcceptsBool)
{
	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);

	// VEC2-mode comparison: its Result is a bvec, so the bool condition must reject it.
	Vec2LiteralNode* FirstVector = new Vec2LiteralNode();
	FirstVector->SetData(glm::vec2(0.0f, 5.0f));
	Vec2LiteralNode* SecondVector = new Vec2LiteralNode();
	SecondVector->SetData(glm::vec2(1.0f, 1.0f));
	GreaterThanNode* VectorComparison = new GreaterThanNode();
	BranchNode* VectorBranch = new BranchNode();
	ASSERT_TRUE(LocalNodeArea->AddNode(FirstVector));
	ASSERT_TRUE(LocalNodeArea->AddNode(SecondVector));
	ASSERT_TRUE(LocalNodeArea->AddNode(VectorComparison));
	ASSERT_TRUE(LocalNodeArea->AddNode(VectorBranch));

	ASSERT_TRUE(LocalNodeArea->TryToConnect(FirstVector, 0, VectorComparison, 1));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(SecondVector, 0, VectorComparison, 2));
	ASSERT_EQ(VectorComparison->GetActiveINDataType(), "VEC2");

	EXPECT_FALSE(LocalNodeArea->TryToConnect(VectorComparison, 1, VectorBranch, 1));

	// INT-mode comparison: its Result is BOOL, a valid branch condition.
	IntegerLiteralNode* FirstInt = new IntegerLiteralNode();
	FirstInt->SetData(5);
	IntegerLiteralNode* SecondInt = new IntegerLiteralNode();
	SecondInt->SetData(1);
	GreaterThanNode* ScalarComparison = new GreaterThanNode();
	BranchNode* ScalarBranch = new BranchNode();
	ASSERT_TRUE(LocalNodeArea->AddNode(FirstInt));
	ASSERT_TRUE(LocalNodeArea->AddNode(SecondInt));
	ASSERT_TRUE(LocalNodeArea->AddNode(ScalarComparison));
	ASSERT_TRUE(LocalNodeArea->AddNode(ScalarBranch));

	ASSERT_TRUE(LocalNodeArea->TryToConnect(FirstInt, 0, ScalarComparison, 1));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(SecondInt, 0, ScalarComparison, 2));
	ASSERT_EQ(ScalarComparison->GetActiveINDataType(), "INT");

	EXPECT_TRUE(LocalNodeArea->TryToConnect(ScalarComparison, 1, ScalarBranch, 1));

	NODE_SYSTEM.Clear();
}

TEST(ExecutionFlowNodesTests, ComparisonNode_MultiTypeProducer_ResolvesProducerType)
{
	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);

	// Two arithmetic producers, each outputting a negative FLOAT.
	FloatLiteralNode* FloatA = new FloatLiteralNode();
	FloatA->SetData(-2.0f);
	FloatLiteralNode* FloatB = new FloatLiteralNode();
	FloatB->SetData(-1.0f);
	ArithmeticAddNode* FirstAddNode = new ArithmeticAddNode();  // Result = -2.0 (B disconnected = 0).
	ArithmeticAddNode* SecondAddNode = new ArithmeticAddNode(); // Result = -1.0.
	LessThanNode* CompareNode = new LessThanNode();

	ASSERT_TRUE(LocalNodeArea->AddNode(FloatA));
	ASSERT_TRUE(LocalNodeArea->AddNode(FloatB));
	ASSERT_TRUE(LocalNodeArea->AddNode(FirstAddNode));
	ASSERT_TRUE(LocalNodeArea->AddNode(SecondAddNode));
	ASSERT_TRUE(LocalNodeArea->AddNode(CompareNode));

	// Data: literal => add node A input.
	ASSERT_TRUE(LocalNodeArea->TryToConnect(FloatA, 0, FirstAddNode, 1));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(FloatB, 0, SecondAddNode, 1));
	// Data: add node Result -> comparison A and B inputs.
	ASSERT_TRUE(LocalNodeArea->TryToConnect(FirstAddNode, 1, CompareNode, 1));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(SecondAddNode, 1, CompareNode, 2));
	// Execution chain: FirstAddNode => SecondAddNode => CompareNode.
	ASSERT_TRUE(LocalNodeArea->TryToConnect(FirstAddNode, 0, SecondAddNode, 0));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(SecondAddNode, 0, CompareNode, 0));

	// Producers correctly self-identify as FLOAT.
	EXPECT_EQ(FirstAddNode->GetActiveINDataType(), "FLOAT");
	EXPECT_EQ(SecondAddNode->GetActiveINDataType(), "FLOAT");
	EXPECT_EQ(CompareNode->GetActiveINDataType(), "FLOAT");

	ASSERT_TRUE(LocalNodeArea->SetExecutionEntryNode(FirstAddNode));
	LocalNodeArea->ExecuteNodeNetwork();

	NodeSocket* ComparisonResultSocket = CompareNode->GetSocketByIndex(1, NodeSocket::SocketFlow::Output);
	ASSERT_NE(ComparisonResultSocket, nullptr);
	bool ComparisonResult = *reinterpret_cast<bool*>(ComparisonResultSocket->GetData());
	EXPECT_TRUE(ComparisonResult);

	NODE_SYSTEM.Clear();
}

// BranchNode executes only the first node connected to its output.
// Its two connections are the third and the eleventh in the area (keys "2" and "10" in the saved file).
TEST(ExecutionFlowNodesTests, SaveLoad_BranchOutputWithTwoConnections_ExecutesSameNodeAfterLoad)
{
	NODE_SYSTEM.Clear();

	NodeArea* SourceArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(SourceArea, nullptr);
	SourceArea->SetSaveExecutedNodes(true);

	BeginNode* StartNode = new BeginNode();
	ASSERT_TRUE(SourceArea->AddNode(StartNode));
	BranchNode* Branch = new BranchNode();
	Branch->SetName("Branch");
	ASSERT_TRUE(SourceArea->AddNode(Branch));
	BoolLiteralNode* Condition = TEST_TOOLS.CreateBoolLiteralNode(true);
	ASSERT_TRUE(SourceArea->AddNode(Condition));

	BoolVariableNode* FirstTarget = new BoolVariableNode();
	FirstTarget->SetName("First target");
	ASSERT_TRUE(SourceArea->AddNode(FirstTarget));
	BoolVariableNode* SecondTarget = new BoolVariableNode();
	SecondTarget->SetName("Second target");
	ASSERT_TRUE(SourceArea->AddNode(SecondTarget));

	ASSERT_TRUE(SourceArea->TryToConnect(StartNode, 0, Branch, 0));
	ASSERT_TRUE(SourceArea->TryToConnect(Condition, 0, Branch, 1));
	ASSERT_TRUE(SourceArea->TryToConnect(Branch, 0, FirstTarget, 0));

	// Unrelated connections, they are never executed.
	for (int i = 0; i < 7; i++)
	{
		BoolVariableNode* UnrelatedOutNode = new BoolVariableNode();
		ASSERT_TRUE(SourceArea->AddNode(UnrelatedOutNode));
		BoolVariableNode* UnrelatedInNode = new BoolVariableNode();
		ASSERT_TRUE(SourceArea->AddNode(UnrelatedInNode));
		ASSERT_TRUE(SourceArea->TryToConnect(UnrelatedOutNode, 0, UnrelatedInNode, 0));
	}

	ASSERT_EQ(SourceArea->GetConnectionCount(), 10);
	// No limit, like it was before v0.5.0.
	Branch->GetSocketByIndex(0, NodeSocket::SocketFlow::Output)->SetMaxConnections(UINT_MAX);
	ASSERT_TRUE(SourceArea->TryToConnect(Branch, 0, SecondTarget, 0));

	ASSERT_TRUE(SourceArea->SetExecutionEntryNode(StartNode));
	ASSERT_TRUE(SourceArea->ExecuteNodeNetwork());

	std::vector<std::string> ExecutedBeforeSave;
	for (Node* ExecutedNode : SourceArea->GetLastExecutedNodes())
		ExecutedBeforeSave.push_back(ExecutedNode->GetName());

	ASSERT_FALSE(ExecutedBeforeSave.empty());
	ASSERT_EQ(ExecutedBeforeSave.back(), "First target");

	const std::string SavedArea = SourceArea->ToJson();
	NODE_SYSTEM.DeleteNodeArea(SourceArea);

	NodeArea* LoadedArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LoadedArea, nullptr);
	ASSERT_TRUE(LoadedArea->LoadFromJson(SavedArea));
	ASSERT_EQ(LoadedArea->GetConnectionCount(), 11);
	LoadedArea->SetSaveExecutedNodes(true);
	ASSERT_TRUE(LoadedArea->ExecuteNodeNetwork());

	std::vector<std::string> ExecutedAfterLoad;
	for (Node* ExecutedNode : LoadedArea->GetLastExecutedNodes())
		ExecutedAfterLoad.push_back(ExecutedNode->GetName());

	EXPECT_EQ(ExecutedAfterLoad, ExecutedBeforeSave) << "Saved node network executes differently after load.";

	NODE_SYSTEM.Clear();
}

// Power of a negative base with a fractional exponent is NaN. JSON has no NaN, it is saved as null.
TEST(ExecutionFlowNodesTests, SaveLoad_VariableHoldsNaNAfterExecution_NodeAndConnectionsAreNotDropped)
{
	NODE_SYSTEM.Clear();

	NodeArea* SourceArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(SourceArea, nullptr);

	BeginNode* StartNode = new BeginNode();
	FloatLiteralNode* Base = TEST_TOOLS.CreateFloatLiteralNode(-2.0f);
	FloatLiteralNode* Exponent = TEST_TOOLS.CreateFloatLiteralNode(0.5f);
	BaseArithmeticOperatorNode* Power = TEST_TOOLS.CreateBaseArithmeticOperatorNode(ArithmeticOperationType::POWER);
	FloatVariableNode* Variable = TEST_TOOLS.CreateFloatVariableNode(1.0f);

	ASSERT_TRUE(SourceArea->AddNode(StartNode));
	ASSERT_TRUE(SourceArea->AddNode(Base));
	ASSERT_TRUE(SourceArea->AddNode(Exponent));
	ASSERT_TRUE(SourceArea->AddNode(Power));
	ASSERT_TRUE(SourceArea->AddNode(Variable));

	ASSERT_TRUE(SourceArea->TryToConnect(Base, 0, Power, 1));
	ASSERT_TRUE(SourceArea->TryToConnect(Exponent, 0, Power, 2));
	ASSERT_TRUE(SourceArea->TryToConnect(Power, 0, Variable, 0));
	ASSERT_TRUE(SourceArea->TryToConnect(Power, 1, Variable, 1));
	ASSERT_TRUE(SourceArea->TryToConnect(StartNode, 0, Power, 0));

	ASSERT_TRUE(SourceArea->SetExecutionEntryNode(StartNode));
	ASSERT_TRUE(SourceArea->ExecuteNodeNetwork());
	ASSERT_TRUE(std::isnan(Variable->GetData()));

	const FEUUID VariableID = Variable->GetID();
	const std::string SavedArea = SourceArea->ToJson();
	NODE_SYSTEM.DeleteNodeArea(SourceArea);

	NodeArea* LoadedArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LoadedArea, nullptr);
	ASSERT_TRUE(LoadedArea->LoadFromJson(SavedArea));
	EXPECT_EQ(LoadedArea->GetNodeCount(), 5);
	EXPECT_EQ(LoadedArea->GetConnectionCount(), 5);

	Node* LoadedNode = LoadedArea->GetNodeByID(VariableID);
	ASSERT_NE(LoadedNode, nullptr);
	ASSERT_EQ(LoadedNode->GetType(), "FloatVariableNode");
	EXPECT_TRUE(std::isnan(static_cast<FloatVariableNode*>(LoadedNode)->GetData()));

	NODE_SYSTEM.Clear();
}

TEST(ExecutionFlowNodesTests, SaveLoad_NaNValues_FloatAndVectorNodesAreNotDropped)
{
	NODE_SYSTEM.Clear();

	const float NaN = std::numeric_limits<float>::quiet_NaN();

	NodeArea* SourceArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(SourceArea, nullptr);

	FloatLiteralNode* FloatLiteral = new FloatLiteralNode();
	FloatLiteral->SetData(NaN);
	FloatVariableNode* FloatVariable = new FloatVariableNode();
	FloatVariable->SetData(NaN);
	Vec2LiteralNode* Vec2Literal = new Vec2LiteralNode();
	Vec2Literal->SetData(glm::vec2(NaN, 2.0f));
	Vec2VariableNode* Vec2Variable = new Vec2VariableNode();
	Vec2Variable->SetData(glm::vec2(1.0f, NaN));
	Vec3LiteralNode* Vec3Literal = new Vec3LiteralNode();
	Vec3Literal->SetData(glm::vec3(1.0f, NaN, 3.0f));
	Vec3VariableNode* Vec3Variable = new Vec3VariableNode();
	Vec3Variable->SetData(glm::vec3(1.0f, 2.0f, NaN));
	Vec4LiteralNode* Vec4Literal = new Vec4LiteralNode();
	Vec4Literal->SetData(glm::vec4(1.0f, 2.0f, NaN, 4.0f));
	Vec4VariableNode* Vec4Variable = new Vec4VariableNode();
	Vec4Variable->SetData(glm::vec4(1.0f, 2.0f, 3.0f, NaN));

	const std::vector<Node*> SourceNodes = { FloatLiteral, FloatVariable, Vec2Literal, Vec2Variable, Vec3Literal, Vec3Variable, Vec4Literal, Vec4Variable };
	for (size_t i = 0; i < SourceNodes.size(); i++)
		ASSERT_TRUE(SourceArea->AddNode(SourceNodes[i]));

	const std::string SavedArea = SourceArea->ToJson();
	NODE_SYSTEM.DeleteNodeArea(SourceArea);

	NodeArea* LoadedArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LoadedArea, nullptr);
	ASSERT_TRUE(LoadedArea->LoadFromJson(SavedArea));
	EXPECT_EQ(LoadedArea->GetNodeCount(), 8);

	ASSERT_EQ(LoadedArea->GetNodesByType<FloatLiteralNode>().size(), 1);
	EXPECT_TRUE(std::isnan(LoadedArea->GetNodesByType<FloatLiteralNode>()[0]->GetData()));

	ASSERT_EQ(LoadedArea->GetNodesByType<FloatVariableNode>().size(), 1);
	EXPECT_TRUE(std::isnan(LoadedArea->GetNodesByType<FloatVariableNode>()[0]->GetData()));

	ASSERT_EQ(LoadedArea->GetNodesByType<Vec2LiteralNode>().size(), 1);
	const glm::vec2 LoadedVec2Literal = LoadedArea->GetNodesByType<Vec2LiteralNode>()[0]->GetData();
	EXPECT_TRUE(std::isnan(LoadedVec2Literal.x));
	EXPECT_EQ(LoadedVec2Literal.y, 2.0f);

	ASSERT_EQ(LoadedArea->GetNodesByType<Vec2VariableNode>().size(), 1);
	const glm::vec2 LoadedVec2Variable = LoadedArea->GetNodesByType<Vec2VariableNode>()[0]->GetData();
	EXPECT_EQ(LoadedVec2Variable.x, 1.0f);
	EXPECT_TRUE(std::isnan(LoadedVec2Variable.y));

	ASSERT_EQ(LoadedArea->GetNodesByType<Vec3LiteralNode>().size(), 1);
	const glm::vec3 LoadedVec3Literal = LoadedArea->GetNodesByType<Vec3LiteralNode>()[0]->GetData();
	EXPECT_EQ(LoadedVec3Literal.x, 1.0f);
	EXPECT_TRUE(std::isnan(LoadedVec3Literal.y));
	EXPECT_EQ(LoadedVec3Literal.z, 3.0f);

	ASSERT_EQ(LoadedArea->GetNodesByType<Vec3VariableNode>().size(), 1);
	const glm::vec3 LoadedVec3Variable = LoadedArea->GetNodesByType<Vec3VariableNode>()[0]->GetData();
	EXPECT_EQ(LoadedVec3Variable.y, 2.0f);
	EXPECT_TRUE(std::isnan(LoadedVec3Variable.z));

	ASSERT_EQ(LoadedArea->GetNodesByType<Vec4LiteralNode>().size(), 1);
	const glm::vec4 LoadedVec4Literal = LoadedArea->GetNodesByType<Vec4LiteralNode>()[0]->GetData();
	EXPECT_EQ(LoadedVec4Literal.y, 2.0f);
	EXPECT_TRUE(std::isnan(LoadedVec4Literal.z));
	EXPECT_EQ(LoadedVec4Literal.w, 4.0f);

	ASSERT_EQ(LoadedArea->GetNodesByType<Vec4VariableNode>().size(), 1);
	const glm::vec4 LoadedVec4Variable = LoadedArea->GetNodesByType<Vec4VariableNode>()[0]->GetData();
	EXPECT_EQ(LoadedVec4Variable.z, 3.0f);
	EXPECT_TRUE(std::isnan(LoadedVec4Variable.w));

	NODE_SYSTEM.Clear();
}

// Execution of every node is a nested call, so a ring that never ends would use the whole stack.
TEST(ExecutionFlowNodesTests, ExecuteNodeNetwork_EndlessRing_IsStoppedBeforeStackOverflow)
{
	size_t TotalStackSize = 0;
	size_t RemainingStackSize = 0;
	if (!NODE_CORE.GetStackInformation(TotalStackSize, RemainingStackSize))
		GTEST_SKIP() << "Stack size can not be measured on this platform.";

	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);
	LocalNodeArea->SetSaveExecutedNodes(true);

	IntegerVariableNode* FirstNode = new IntegerVariableNode();
	IntegerVariableNode* SecondNode = new IntegerVariableNode();
	ASSERT_TRUE(LocalNodeArea->AddNode(FirstNode));
	ASSERT_TRUE(LocalNodeArea->AddNode(SecondNode));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(FirstNode, 0, SecondNode, 0));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(SecondNode, 0, FirstNode, 0));
	ASSERT_TRUE(LocalNodeArea->SetExecutionEntryNode(FirstNode));

	EXPECT_FALSE(NODE_SYSTEM.WasLastExecutionStoppedByStackLimit());
	EXPECT_FALSE(LocalNodeArea->ExecuteNodeNetwork());
	EXPECT_TRUE(NODE_SYSTEM.WasLastExecutionStoppedByStackLimit());
	EXPECT_GT(LocalNodeArea->GetLastExecutedNodes().size(), 2);

	// After the ring is opened the area executes as usual.
	ASSERT_TRUE(LocalNodeArea->TryToDisconnect(SecondNode, 0, FirstNode, 0));
	EXPECT_TRUE(LocalNodeArea->ExecuteNodeNetwork());
	EXPECT_FALSE(NODE_SYSTEM.WasLastExecutionStoppedByStackLimit());
	EXPECT_EQ(LocalNodeArea->GetLastExecutedNodes().size(), 2);

	NODE_SYSTEM.Clear();
}

TEST(ExecutionFlowNodesTests, ExecuteNodeNetwork_EndlessRing_SmallerStackReserve_ExecutesMoreNodes)
{
	size_t TotalStackSize = 0;
	size_t RemainingStackSize = 0;
	if (!NODE_CORE.GetStackInformation(TotalStackSize, RemainingStackSize))
		GTEST_SKIP() << "Stack size can not be measured on this platform.";

	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);
	LocalNodeArea->SetSaveExecutedNodes(true);

	IntegerVariableNode* FirstNode = new IntegerVariableNode();
	IntegerVariableNode* SecondNode = new IntegerVariableNode();
	ASSERT_TRUE(LocalNodeArea->AddNode(FirstNode));
	ASSERT_TRUE(LocalNodeArea->AddNode(SecondNode));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(FirstNode, 0, SecondNode, 0));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(SecondNode, 0, FirstNode, 0));
	ASSERT_TRUE(LocalNodeArea->SetExecutionEntryNode(FirstNode));

	EXPECT_FALSE(LocalNodeArea->ExecuteNodeNetwork());
	const size_t ExecutedWithDefaultReserve = LocalNodeArea->GetLastExecutedNodes().size();

	// No more than a quarter of the stack is used as a reserve, so the half is taken from what is really used.
	const size_t DefaultReserve = NODE_CORE.GetStackReserveSize();
	const size_t UsedReserve = DefaultReserve < TotalStackSize / 4 ? DefaultReserve : TotalStackSize / 4;
	NODE_CORE.SetStackReserveSize(UsedReserve / 2);

	EXPECT_FALSE(LocalNodeArea->ExecuteNodeNetwork());
	const size_t ExecutedWithSmallerReserve = LocalNodeArea->GetLastExecutedNodes().size();

	NODE_CORE.SetStackReserveSize(DefaultReserve);

	EXPECT_GT(ExecutedWithSmallerReserve, ExecutedWithDefaultReserve);

	NODE_SYSTEM.Clear();
}

TEST(ExecutionFlowNodesTests, WasLastExecutionStoppedByStackLimit_IsResetByClear)
{
	size_t TotalStackSize = 0;
	size_t RemainingStackSize = 0;
	if (!NODE_CORE.GetStackInformation(TotalStackSize, RemainingStackSize))
		GTEST_SKIP() << "Stack size can not be measured on this platform.";

	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);

	IntegerVariableNode* FirstNode = new IntegerVariableNode();
	IntegerVariableNode* SecondNode = new IntegerVariableNode();
	ASSERT_TRUE(LocalNodeArea->AddNode(FirstNode));
	ASSERT_TRUE(LocalNodeArea->AddNode(SecondNode));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(FirstNode, 0, SecondNode, 0));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(SecondNode, 0, FirstNode, 0));
	ASSERT_TRUE(LocalNodeArea->SetExecutionEntryNode(FirstNode));

	EXPECT_FALSE(LocalNodeArea->ExecuteNodeNetwork());
	EXPECT_TRUE(NODE_SYSTEM.WasLastExecutionStoppedByStackLimit());

	NODE_SYSTEM.Clear();
	EXPECT_FALSE(NODE_SYSTEM.WasLastExecutionStoppedByStackLimit());
}

// Passes EXECUTE on until it was executed LapLimit times, then it breaks the ring.
class RingBreakingNode : public Node
{
public:
	int LapLimit = 0;
	int LapCount = 0;

	RingBreakingNode() : Node()
	{
		Type = "RingBreakingNode";
		AddSocket(new NodeSocket(this, "EXECUTE", "in", NodeSocket::SocketFlow::Input));
		AddSocket(new NodeSocket(this, "EXECUTE", "out", NodeSocket::SocketFlow::Output));
	}

protected:
	void SocketEvent(NodeSocket* OwnSocket, NodeSocket* ConnectedSocket, NODE_SOCKET_EVENT EventType) override
	{
		if (EventType != EXECUTE)
			return;

		LapCount++;
		if (LapCount >= LapLimit)
			return;

		if (!Output[0]->GetConnectedSockets().empty())
			ParentArea->TriggerSocketEvent(Output[0], Output[0]->GetConnectedSockets()[0], EXECUTE);
	}
};

TEST(ExecutionFlowNodesTests, ExecuteNodeNetwork_RingThatEndsByItself_IsExecutedToTheEnd)
{
	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);
	LocalNodeArea->SetSaveExecutedNodes(true);

	RingBreakingNode* BreakingNode = new RingBreakingNode();
	BreakingNode->LapLimit = 100;
	IntegerVariableNode* Variable = new IntegerVariableNode();
	ASSERT_TRUE(LocalNodeArea->AddNode(BreakingNode));
	ASSERT_TRUE(LocalNodeArea->AddNode(Variable));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(BreakingNode, 0, Variable, 0));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(Variable, 0, BreakingNode, 0));
	ASSERT_TRUE(LocalNodeArea->SetExecutionEntryNode(BreakingNode));

	EXPECT_TRUE(LocalNodeArea->ExecuteNodeNetwork());
	EXPECT_FALSE(NODE_SYSTEM.WasLastExecutionStoppedByStackLimit());
	EXPECT_EQ(BreakingNode->LapCount, 100);
	// Breaking node is executed 100 times, variable node 99 times.
	EXPECT_EQ(LocalNodeArea->GetLastExecutedNodes().size(), 199);

	NODE_SYSTEM.Clear();
}

// Condition for a WhileLoopNode that stays true until it was read ReadLimit times, so a loop that does not end by itself can not hang the test.
class CountingConditionNode : public Node
{
public:
	int ReadLimit = 0;
	int ReadCount = 0;
	bool bValue = true;

	CountingConditionNode() : Node()
	{
		Type = "CountingConditionNode";
		AddSocket(new NodeSocket(this, "BOOL", "out", NodeSocket::SocketFlow::Output));
		Output[0]->SetFunctionToOutputData([this]() -> void* {
			ReadCount++;
			bValue = ReadCount < ReadLimit;
			return &bValue;
		});
	}
};

// After the stack limit stopped an endless ring in the body of a WhileLoopNode, nothing can be executed anymore,
// so the loop has to end although its condition is still true.
TEST(ExecutionFlowNodesTests, WhileLoopNode_EndlessRingInBody_LoopEndsAfterStackLimitStop)
{
	size_t TotalStackSize = 0;
	size_t RemainingStackSize = 0;
	if (!NODE_CORE.GetStackInformation(TotalStackSize, RemainingStackSize))
		GTEST_SKIP() << "Stack size can not be measured on this platform.";

	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);
	LocalNodeArea->SetSaveExecutedNodes(true);

	WhileLoopNode* While = new WhileLoopNode();
	CountingConditionNode* Condition = new CountingConditionNode();
	Condition->ReadLimit = 1000;
	IntegerVariableNode* FirstNode = new IntegerVariableNode();
	IntegerVariableNode* SecondNode = new IntegerVariableNode();
	IntegerVariableNode* NodeAfterLoop = new IntegerVariableNode();
	ASSERT_TRUE(LocalNodeArea->AddNode(While));
	ASSERT_TRUE(LocalNodeArea->AddNode(Condition));
	ASSERT_TRUE(LocalNodeArea->AddNode(FirstNode));
	ASSERT_TRUE(LocalNodeArea->AddNode(SecondNode));
	ASSERT_TRUE(LocalNodeArea->AddNode(NodeAfterLoop));

	// Condition => While, While "Loop Body" => endless ring of two nodes, While "Completed" => NodeAfterLoop.
	ASSERT_TRUE(LocalNodeArea->TryToConnect(Condition, 0, While, 1));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(While, 0, FirstNode, 0));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(FirstNode, 0, SecondNode, 0));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(SecondNode, 0, FirstNode, 0));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(While, 1, NodeAfterLoop, 0));
	ASSERT_TRUE(LocalNodeArea->SetExecutionEntryNode(While));

	EXPECT_FALSE(LocalNodeArea->ExecuteNodeNetwork());
	EXPECT_TRUE(NODE_SYSTEM.WasLastExecutionStoppedByStackLimit());

	// The loop ended by itself, not because the condition ran out.
	EXPECT_LT(Condition->ReadCount, Condition->ReadLimit);

	// "Completed" is not triggered for a run that was stopped.
	const std::vector<Node*> ExecutedNodes = LocalNodeArea->GetLastExecutedNodes();
	EXPECT_GT(ExecutedNodes.size(), 2);
	size_t NodeAfterLoopExecutionCount = 0;
	for (size_t i = 0; i < ExecutedNodes.size(); i++)
	{
		if (ExecutedNodes[i] == NodeAfterLoop)
			NodeAfterLoopExecutionCount++;
	}
	EXPECT_EQ(NodeAfterLoopExecutionCount, 0);

	// After the ring is opened the loop works as usual: the body runs until the condition becomes false, then "Completed".
	ASSERT_TRUE(LocalNodeArea->TryToDisconnect(SecondNode, 0, FirstNode, 0));
	Condition->ReadCount = 0;
	Condition->ReadLimit = 5;
	EXPECT_TRUE(LocalNodeArea->ExecuteNodeNetwork());
	EXPECT_FALSE(NODE_SYSTEM.WasLastExecutionStoppedByStackLimit());
	EXPECT_EQ(Condition->ReadCount, 5);
	// While once, four passes of the body with two nodes each, then NodeAfterLoop.
	EXPECT_EQ(LocalNodeArea->GetLastExecutedNodes().size(), 10);

	NODE_SYSTEM.Clear();
}

static EventCountingNode* AddEventListener(NodeArea* Area, const std::string& SocketType)
{
	EventCountingNode* Listener = new EventCountingNode();
	Listener->AddSocket(new NodeSocket(Listener, SocketType, "in", NodeSocket::SocketFlow::Input));
	Area->AddNode(Listener);

	return Listener;
}

// Connects two readers to the value output of the node and, for a variable node, one node to its EXECUTE output, then changes the value with SetData.
template<typename NodeType, typename ValueType>
static void CheckUpdateAfterSetData(const std::string& SocketType, const bool bIsVariable, const ValueType NewValue)
{
	SCOPED_TRACE(SocketType + (bIsVariable ? " variable node" : " literal node"));

	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);

	NodeType* Source = new NodeType();
	ASSERT_TRUE(LocalNodeArea->AddNode(Source));

	// A variable node has its EXECUTE output first and its value output second, a literal node has only the value output.
	const size_t ValueOutputIndex = bIsVariable ? 1 : 0;
	EventCountingNode* FirstReader = AddEventListener(LocalNodeArea, SocketType);
	EventCountingNode* SecondReader = AddEventListener(LocalNodeArea, SocketType);
	ASSERT_TRUE(LocalNodeArea->TryToConnect(Source, ValueOutputIndex, FirstReader, 0));
	ASSERT_TRUE(LocalNodeArea->TryToConnect(Source, ValueOutputIndex, SecondReader, 0));

	EventCountingNode* NextInExecutionFlow = nullptr;
	if (bIsVariable)
	{
		NextInExecutionFlow = AddEventListener(LocalNodeArea, "EXECUTE");
		ASSERT_TRUE(LocalNodeArea->TryToConnect(Source, 0, NextInExecutionFlow, 0));
	}

	Source->SetData(NewValue);

	EXPECT_EQ(Source->GetData(), NewValue);
	EXPECT_EQ(FirstReader->GetUpdateCount(), 1);
	EXPECT_EQ(SecondReader->GetUpdateCount(), 1);
	if (NextInExecutionFlow != nullptr)
	{
		EXPECT_EQ(NextInExecutionFlow->GetUpdateCount(), 0);
		EXPECT_EQ(NextInExecutionFlow->GetExecuteCount(), 0);
	}

	NODE_SYSTEM.Clear();
}

// A value that is changed with SetData is announced with UPDATE to every reader of the value output, and never through the EXECUTE output.
TEST(ExecutionFlowNodesTests, VariableNodes_SetData_SendsUpdateToEveryReaderOfValueOutput)
{
	CheckUpdateAfterSetData<IntegerVariableNode, int>("INT", true, 5);
	CheckUpdateAfterSetData<FloatVariableNode, float>("FLOAT", true, 2.5f);
	CheckUpdateAfterSetData<Vec2VariableNode, glm::vec2>("VEC2", true, glm::vec2(1.0f, 2.0f));
	CheckUpdateAfterSetData<Vec3VariableNode, glm::vec3>("VEC3", true, glm::vec3(1.0f, 2.0f, 3.0f));
	CheckUpdateAfterSetData<Vec4VariableNode, glm::vec4>("VEC4", true, glm::vec4(1.0f, 2.0f, 3.0f, 4.0f));
	CheckUpdateAfterSetData<BoolVariableNode, bool>("BOOL", true, true);
	CheckUpdateAfterSetData<BoolVec2VariableNode, glm::bvec2>("BVEC2", true, glm::bvec2(true, false));
	CheckUpdateAfterSetData<BoolVec3VariableNode, glm::bvec3>("BVEC3", true, glm::bvec3(true, false, true));
	CheckUpdateAfterSetData<BoolVec4VariableNode, glm::bvec4>("BVEC4", true, glm::bvec4(true, false, true, true));
}

TEST(ExecutionFlowNodesTests, LiteralNodes_SetData_SendsUpdateToEveryReader)
{
	CheckUpdateAfterSetData<IntegerLiteralNode, int>("INT", false, 5);
	CheckUpdateAfterSetData<FloatLiteralNode, float>("FLOAT", false, 2.5f);
	CheckUpdateAfterSetData<Vec2LiteralNode, glm::vec2>("VEC2", false, glm::vec2(1.0f, 2.0f));
	CheckUpdateAfterSetData<Vec3LiteralNode, glm::vec3>("VEC3", false, glm::vec3(1.0f, 2.0f, 3.0f));
	CheckUpdateAfterSetData<Vec4LiteralNode, glm::vec4>("VEC4", false, glm::vec4(1.0f, 2.0f, 3.0f, 4.0f));
	CheckUpdateAfterSetData<BoolLiteralNode, bool>("BOOL", false, true);
	CheckUpdateAfterSetData<BoolVec2LiteralNode, glm::bvec2>("BVEC2", false, glm::bvec2(true, false));
	CheckUpdateAfterSetData<BoolVec3LiteralNode, glm::bvec3>("BVEC3", false, glm::bvec3(true, false, true));
	CheckUpdateAfterSetData<BoolVec4LiteralNode, glm::bvec4>("BVEC4", false, glm::bvec4(true, false, true, true));
}

// A node that is not in an area has nobody to tell, SetData only keeps the value.
TEST(ExecutionFlowNodesTests, VariableAndLiteralNodes_SetData_NodeNotInArea_KeepsValue)
{
	IntegerVariableNode* Variable = new IntegerVariableNode();
	Variable->SetData(7);
	EXPECT_EQ(Variable->GetData(), 7);
	delete Variable;

	BoolLiteralNode* Literal = new BoolLiteralNode();
	Literal->SetData(true);
	EXPECT_TRUE(Literal->GetData());
	delete Literal;
}

namespace
{
	const std::vector<std::string>& GetLimitedNodeTypes()
	{
		static const std::vector<std::string> Types = {
			"BranchNode", "SequenceNode", "LoopNode", "WhileLoopNode",
			"ArithmeticAddNode", "ArithmeticSubtractNode", "ArithmeticMultiplyNode", "ArithmeticDivideNode", "ArithmeticModulusNode", "ArithmeticPowerNode",
			"EqualNode", "NotEqualNode", "LessThanNode", "LessThanOrEqualNode", "GreaterThanNode", "GreaterThanOrEqualNode",
			"LogicalANDOperatorNode", "LogicalOROperatorNode", "LogicalXOROperatorNode", "LogicalNOTOperatorNode",
			"IntegerVariableNode", "FloatVariableNode", "Vec2VariableNode", "Vec3VariableNode", "Vec4VariableNode",
			"BoolVariableNode", "BoolVec2VariableNode", "BoolVec3VariableNode", "BoolVec4VariableNode"
		};

		return Types;
	}

	// Node with one socket that fits the given socket.
	Node* AddPartnerOf(NodeArea* Area, const NodeSocket* Socket)
	{
		EventCountingNode* Partner = new EventCountingNode();
		Partner->AddSocket(new NodeSocket(Partner, Socket->GetAllowedTypes()[0], "Partner", !Socket->GetFlowDirection()));
		Area->AddNode(Partner);
		return Partner;
	}
}

TEST(ExecutionFlowNodesTests, LibraryNodes_ExecuteOutputsAndDataInputs_TakeOneConnection)
{
	for (const std::string& NodeType : GetLimitedNodeTypes())
	{
		for (const NodeSocket::SocketFlow Flow : { NodeSocket::SocketFlow::Input, NodeSocket::SocketFlow::Output })
		{
			NODE_SYSTEM.Clear();
			NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
			Node* Tested = NODE_FACTORY.CreateNode(NodeType);
			ASSERT_NE(Tested, nullptr) << NodeType;
			ASSERT_TRUE(Area->AddNode(Tested));

			int CallbackCount = 0;
			ASSERT_TRUE(Area->AddNodeEventCallback([&](Node*, NODE_EVENT) { CallbackCount++; }));

			const bool bOutput = Flow == NodeSocket::SocketFlow::Output;
			const size_t SocketCount = bOutput ? Tested->GetOutputSocketCount() : Tested->GetInputSocketCount();
			for (size_t i = 0; i < SocketCount; i++)
			{
				SCOPED_TRACE(NodeType + (bOutput ? ", output " : ", input ") + std::to_string(i));
				const NodeSocket* Socket = Tested->GetSocketByIndex(i, Flow);
				const bool bLimited = bOutput == (Socket->GetAllowedTypes()[0] == "EXECUTE");
				EXPECT_EQ(Socket->GetMaxConnections(), bLimited ? 1 : UINT_MAX);
				if (!bLimited)
					continue;

				Node* First = AddPartnerOf(Area, Socket);
				Node* Second = AddPartnerOf(Area, Socket);
				auto TryToConnect = [&](Node* Partner) { return bOutput ? Area->TryToConnect(Tested, i, Partner, 0) : Area->TryToConnect(Partner, 0, Tested, i); };
				ASSERT_TRUE(TryToConnect(First));

				CallbackCount = 0;
				EXPECT_FALSE(TryToConnect(Second));
				EXPECT_EQ(CallbackCount, 0);
				EXPECT_EQ(Socket->GetConnectedSockets(), std::vector<NodeSocket*>{ First->GetSocketByIndex(0, !Flow) });

				ASSERT_TRUE(Area->Delete(First));
				EXPECT_TRUE(TryToConnect(Second));
			}
		}
	}

	NODE_SYSTEM.Clear();
}

// While a connection is being made, a callback connects the same output. The output is full then, so only the connection of the callback is made.
TEST(ExecutionFlowNodesTests, ConnectionLimit_ReachedInBeforeConnectedCallback_ConnectionIsRefused)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	BranchNode* Branch = new BranchNode();
	ASSERT_TRUE(Area->AddNode(Branch));
	Node* First = AddPartnerOf(Area, Branch->GetSocketByIndex(0, NodeSocket::SocketFlow::Output));
	Node* Second = AddPartnerOf(Area, Branch->GetSocketByIndex(0, NodeSocket::SocketFlow::Output));

	bool bCallbackDone = false;
	ASSERT_TRUE(Area->AddNodeEventCallback([&](Node*, const NODE_EVENT Event) {
		if (Event != BEFORE_CONNECTED || bCallbackDone)
			return;

		bCallbackDone = true;
		Area->TryToConnect(Branch, 0, Second, 0);
	}));

	EXPECT_FALSE(Area->TryToConnect(Branch, 0, First, 0));
	EXPECT_TRUE(Area->IsConnected(Branch, 0, Second, 0));
	EXPECT_EQ(Area->GetConnectionCount(), 1);

	NODE_SYSTEM.Clear();
}

TEST(ExecutionFlowNodesTests, ConnectionLimit_OfEverySocket_IsCopiedAndSaved)
{
	ArithmeticAddNode* Source = new ArithmeticAddNode();
	const std::vector<NodeSocket::SocketFlow> Flows = { NodeSocket::SocketFlow::Input, NodeSocket::SocketFlow::Output };
	for (const NodeSocket::SocketFlow Flow : Flows)
	{
		Source->GetSocketByIndex(0, Flow)->SetMaxConnections(3);
		Source->GetSocketByIndex(1, Flow)->SetMaxConnections(UINT_MAX);
	}

	ArithmeticAddNode* Copied = static_cast<ArithmeticAddNode*>(NODE_FACTORY.CopyNode("ArithmeticAddNode", *Source));
	ASSERT_NE(Copied, nullptr);
	ArithmeticAddNode* Loaded = new ArithmeticAddNode();
	ASSERT_TRUE(Loaded->FromJson(Source->ToJson()));

	for (const NodeSocket::SocketFlow Flow : Flows)
	{
		for (ArithmeticAddNode* CurrentNode : { Copied, Loaded })
		{
			EXPECT_EQ(CurrentNode->GetSocketByIndex(0, Flow)->GetMaxConnections(), 3);
			EXPECT_EQ(CurrentNode->GetSocketByIndex(1, Flow)->GetMaxConnections(), UINT_MAX);
		}
	}

	delete Source;
	delete Copied;
	delete Loaded;
}