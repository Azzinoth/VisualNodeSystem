#include "NodeAreaGeneralTests.h"
using namespace VisNodeSys;

TEST(NodeAreaGeneralTests, GetNodeByID)
{
	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);
	ASSERT_EQ(LocalNodeArea->GetNodeCount(), 0);

	Node* NewNode = new Node();
	ASSERT_EQ(LocalNodeArea->GetNodeCount(), 0);
	ASSERT_EQ(LocalNodeArea->GetNodeByID(NewNode->GetID()), nullptr);

	LocalNodeArea->AddNode(NewNode);
	ASSERT_EQ(LocalNodeArea->GetNodeCount(), 1);
	ASSERT_EQ(LocalNodeArea->GetNodeByID(NewNode->GetID()), NewNode);
	
	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, GetNodesByNameBasic)
{
	NODE_SYSTEM.Clear();

	std::vector<Node*> FoundNodes;
	std::vector<Node*> NodesWithSameName;
	bool bFound = false;
	int FoundCounter = 0;

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);
	ASSERT_EQ(LocalNodeArea->GetNodeCount(), 0);

	Node* NewNode = new Node();
	NewNode->SetName("TestNode");
	NodesWithSameName.push_back(NewNode);
	ASSERT_EQ(LocalNodeArea->GetNodeCount(), 0);
	FoundNodes = LocalNodeArea->GetNodesByName("TestNode");
	ASSERT_EQ(FoundNodes.size(), 0);

	// Test that GetNodesByName returns correct node when there is one node with given name.
	LocalNodeArea->AddNode(NewNode);
	ASSERT_EQ(LocalNodeArea->GetNodeCount(), 1);
	FoundNodes = LocalNodeArea->GetNodesByName("TestNode");
	ASSERT_EQ(FoundNodes.size(), 1);
	for (size_t i = 0; i < FoundNodes.size(); i++)
	{
		if (FoundNodes[i] == NewNode)
		{
			bFound = true;
			break;
		}
	}
	ASSERT_EQ(bFound, true);

	// Test that GetNodesByName returns empty vector if there is no node with given name.
	FoundNodes = LocalNodeArea->GetNodesByName("NotTestNode");
	ASSERT_EQ(FoundNodes.size(), 0);

	// Test that GetNodesByName returns all nodes with given name.
	NewNode = new Node();
	NewNode->SetName("TestNode");
	NodesWithSameName.push_back(NewNode);
	LocalNodeArea->AddNode(NewNode);

	FoundNodes = LocalNodeArea->GetNodesByName("TestNode");
	ASSERT_EQ(FoundNodes.size(), 2);

	bFound = false;
	if ((FoundNodes[0] == NodesWithSameName[0] || FoundNodes[1] == NodesWithSameName[0]) &&
		(FoundNodes[0] == NodesWithSameName[1] || FoundNodes[1] == NodesWithSameName[1]))
		bFound = true;
	
	ASSERT_EQ(bFound, true);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, GetNodesByStringType)
{
	NODE_SYSTEM.Clear();

	std::vector<FEUUID> NodesIDList;
	std::vector<FEUUID> GroupCommentsIDList;

	NodeArea* LocalNodeArea = TEST_TOOLS.CreateTinyPopulatedNodeArea(NodesIDList, GroupCommentsIDList);
	ASSERT_NE(LocalNodeArea, nullptr);
	ASSERT_EQ(LocalNodeArea->GetNodeCount(), 11);

	auto CheckIDsInList = [&](std::vector<Node*> NodesToCheck) {
		std::vector<FEUUID> NodesToCheckIDList;
		for (size_t i = 0; i < NodesToCheck.size(); i++)
			NodesToCheckIDList.push_back(NodesToCheck[i]->GetID());

		ASSERT_EQ(TEST_TOOLS.IsFirstIDsListSubsetOfSecond(NodesToCheckIDList, NodesIDList), true);
	};

	std::vector<Node*> FoundNodes = LocalNodeArea->GetNodesByStringType("VisualNode");
	ASSERT_EQ(FoundNodes.size(), 5);
	CheckIDsInList(FoundNodes);

	FoundNodes = LocalNodeArea->GetNodesByStringType("CustomNode");
	ASSERT_EQ(FoundNodes.size(), 1);
	CheckIDsInList(FoundNodes);

	FoundNodes = LocalNodeArea->GetNodesByStringType("CustomNode2");
	ASSERT_EQ(FoundNodes.size(), 1);
	CheckIDsInList(FoundNodes);

	FoundNodes = LocalNodeArea->GetNodesByStringType("CustomNode3");
	ASSERT_EQ(FoundNodes.size(), 1);
	CheckIDsInList(FoundNodes);

	FoundNodes = LocalNodeArea->GetNodesByStringType("CustomNode4");
	ASSERT_EQ(FoundNodes.size(), 1);
	CheckIDsInList(FoundNodes);

	FoundNodes = LocalNodeArea->GetNodesByStringType("CustomNodeStyleDemonstration");
	ASSERT_EQ(FoundNodes.size(), 2);
	CheckIDsInList(FoundNodes);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, GetNodesByType)
{
	NODE_SYSTEM.Clear();

	std::vector<FEUUID> NodesIDList;
	std::vector<FEUUID> GroupCommentsIDList;

	NodeArea* LocalNodeArea = TEST_TOOLS.CreateTinyPopulatedNodeArea(NodesIDList, GroupCommentsIDList);
	ASSERT_NE(LocalNodeArea, nullptr);
	ASSERT_EQ(LocalNodeArea->GetNodeCount(), 11);

	auto CheckIDsInList = [&](std::vector<Node*> NodesToCheck) {
		std::vector<FEUUID> NodesToCheckIDList;
		for (size_t i = 0; i < NodesToCheck.size(); i++)
			NodesToCheckIDList.push_back(NodesToCheck[i]->GetID());

		ASSERT_EQ(TEST_TOOLS.IsFirstIDsListSubsetOfSecond(NodesToCheckIDList, NodesIDList), true);
	};

	std::vector<Node*> FoundNodes = LocalNodeArea->GetNodesByType<Node>();
	ASSERT_EQ(FoundNodes.size(), 11);
	CheckIDsInList(FoundNodes);

	std::vector<CustomNode*> FoundCustomNodes = LocalNodeArea->GetNodesByType<CustomNode>();
	ASSERT_EQ(FoundCustomNodes.size(), 1);
	CheckIDsInList(std::vector<Node*>(FoundCustomNodes.begin(), FoundCustomNodes.end()));

	std::vector<CustomNode2*> FoundCustom2Nodes = LocalNodeArea->GetNodesByType<CustomNode2>();
	ASSERT_EQ(FoundCustom2Nodes.size(), 1);
	CheckIDsInList(std::vector<Node*>(FoundCustom2Nodes.begin(), FoundCustom2Nodes.end()));

	std::vector<CustomNode3*> FoundCustom3Nodes = LocalNodeArea->GetNodesByType<CustomNode3>();
	ASSERT_EQ(FoundCustom3Nodes.size(), 1);
	CheckIDsInList(std::vector<Node*>(FoundCustom3Nodes.begin(), FoundCustom3Nodes.end()));

	std::vector<CustomNode4*> FoundCustom4Nodes = LocalNodeArea->GetNodesByType<CustomNode4>();
	ASSERT_EQ(FoundCustom4Nodes.size(), 1);
	CheckIDsInList(std::vector<Node*>(FoundCustom4Nodes.begin(), FoundCustom4Nodes.end()));

	std::vector<CustomNodeStyleDemonstration*> FoundCustomNodeStyleDemonstrationNodes = LocalNodeArea->GetNodesByType<CustomNodeStyleDemonstration>();
	ASSERT_EQ(FoundCustomNodeStyleDemonstrationNodes.size(), 2);
	CheckIDsInList(std::vector<Node*>(FoundCustomNodeStyleDemonstrationNodes.begin(), FoundCustomNodeStyleDemonstrationNodes.end()));

	// Test that GetNodesByType returns empty vector if there is no node of given type.
	std::vector<CustomNode5*> FoundCustomNode5Nodes = LocalNodeArea->GetNodesByType<CustomNode5>();
	ASSERT_EQ(FoundCustomNode5Nodes.size(), 0);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, TryToDisconnect_WithNonExistentSocketIDs)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();

	Node* NodeA = new Node();
	NodeA->AddSocket(new NodeSocket(NodeA, "TYPE_A", "out", NodeSocket::SocketFlow::Output));
	Area->AddNode(NodeA);

	Node* NodeB = new Node();
	NodeB->AddSocket(new NodeSocket(NodeB, "TYPE_A", "in", NodeSocket::SocketFlow::Input));
	Area->AddNode(NodeB);
	ASSERT_TRUE(Area->TryToConnect(NodeA, 0, NodeB, 0));
	ASSERT_EQ(Area->GetConnectionCount(), 1);

	EXPECT_FALSE(Area->TryToDisconnect(NodeA, GenerateID(), NodeB, GenerateID()));
	EXPECT_EQ(Area->GetConnectionCount(), 1);
	EXPECT_TRUE(Area->IsConnected(NodeA, NodeB));
	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, IsConnected_WithNonExistentSocketIDs)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();

	Node* NodeA = new Node();
	NodeA->AddSocket(new NodeSocket(NodeA, "TYPE_A", "out", NodeSocket::SocketFlow::Output));
	Area->AddNode(NodeA);

	Node* NodeB = new Node();
	NodeB->AddSocket(new NodeSocket(NodeB, "TYPE_A", "in", NodeSocket::SocketFlow::Input));
	Area->AddNode(NodeB);
	ASSERT_TRUE(Area->TryToConnect(NodeA, 0, NodeB, 0));
	ASSERT_EQ(Area->GetConnectionCount(), 1);

	EXPECT_FALSE(Area->IsConnected(NodeA, GenerateID(), NodeB, GenerateID()));
	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, AddRerouteNodeToConnection_WithNonExistentSocketIDs)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();

	Node* NodeA = new Node();
	NodeA->AddSocket(new NodeSocket(NodeA, "TYPE_A", "out", NodeSocket::SocketFlow::Output));
	Area->AddNode(NodeA);

	Node* NodeB = new Node();
	NodeB->AddSocket(new NodeSocket(NodeB, "TYPE_A", "in", NodeSocket::SocketFlow::Input));
	Area->AddNode(NodeB);
	ASSERT_TRUE(Area->TryToConnect(NodeA, 0, NodeB, 0));
	ASSERT_EQ(Area->GetConnectionCount(), 1);

	EXPECT_FALSE(Area->AddRerouteNodeToConnection(NodeA, GenerateID(), NodeB, GenerateID(), 0, ImVec2(50.0f, 50.0f)));
	EXPECT_EQ(Area->GetRerouteConnectionCount(), 0);
	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, AddRerouteNodeToConnection_SegmentOutOfRangeOnConnectionWithoutReroutes)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();

	Node* NodeA = new Node();
	NodeA->AddSocket(new NodeSocket(NodeA, "TYPE_A", "out", NodeSocket::SocketFlow::Output));
	Area->AddNode(NodeA);

	Node* NodeB = new Node();
	NodeB->AddSocket(new NodeSocket(NodeB, "TYPE_A", "in", NodeSocket::SocketFlow::Input));
	Area->AddNode(NodeB);
	ASSERT_TRUE(Area->TryToConnect(NodeA, 0, NodeB, 0));
	ASSERT_EQ(Area->GetConnectionSegments(NodeA, 0, NodeB, 0).size(), 1);

	EXPECT_EQ(Area->AddRerouteNodeToConnection(NodeA, 0, NodeB, 0, 1, ImVec2(50.0f, 50.0f)), nullptr);
	EXPECT_EQ(Area->GetConnectionSegments(NodeA, 0, NodeB, 0).size(), 1);

	// Connect again, so the ID overload also gets a connection without reroute nodes.
	ASSERT_TRUE(Area->TryToDisconnect(NodeA, 0, NodeB, 0));
	ASSERT_TRUE(Area->TryToConnect(NodeA, 0, NodeB, 0));
	ASSERT_EQ(Area->GetConnectionSegments(NodeA, 0, NodeB, 0).size(), 1);

	const FEUUID OutSocketID = NodeA->GetSocketIDByIndex(0, NodeSocket::SocketFlow::Output);
	const FEUUID InSocketID = NodeB->GetSocketIDByIndex(0, NodeSocket::SocketFlow::Input);
	EXPECT_EQ(Area->AddRerouteNodeToConnection(NodeA, OutSocketID, NodeB, InSocketID, 1, ImVec2(50.0f, 50.0f)), nullptr);
	EXPECT_EQ(Area->GetConnectionSegments(NodeA, 0, NodeB, 0).size(), 1);

	EXPECT_NE(Area->AddRerouteNodeToConnection(NodeA, 0, NodeB, 0, 0, ImVec2(50.0f, 50.0f)), nullptr);
	EXPECT_EQ(Area->GetConnectionSegments(NodeA, 0, NodeB, 0).size(), 2);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, IsConnected_WithReversedDirectionSocketIDs_ReturnsFalse)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();

	Node* NodeA = new Node();
	NodeA->AddSocket(new NodeSocket(NodeA, "EXECUTE", "IN_A", NodeSocket::SocketFlow::Input));
	NodeA->AddSocket(new NodeSocket(NodeA, "EXECUTE", "OUT_A", NodeSocket::SocketFlow::Output));
	Area->AddNode(NodeA);

	Node* NodeB = new Node();
	NodeB->AddSocket(new NodeSocket(NodeB, "EXECUTE", "IN_B", NodeSocket::SocketFlow::Input));
	NodeB->AddSocket(new NodeSocket(NodeB, "EXECUTE", "OUT_B", NodeSocket::SocketFlow::Output));
	Area->AddNode(NodeB);

	ASSERT_TRUE(Area->TryToConnect(NodeA, 0, NodeB, 0));
	ASSERT_EQ(Area->GetConnectionCount(), 1);

	FEUUID NodeAInSocketID = NodeA->GetSocketIDByIndex(0, NodeSocket::SocketFlow::Input);
	FEUUID NodeAOutSocketID = NodeA->GetSocketIDByIndex(0, NodeSocket::SocketFlow::Output);
	FEUUID NodeBInSocketID = NodeB->GetSocketIDByIndex(0, NodeSocket::SocketFlow::Input);
	FEUUID NodeBOutSocketID = NodeB->GetSocketIDByIndex(0, NodeSocket::SocketFlow::Output);

	EXPECT_TRUE(Area->IsConnected(NodeA, NodeAOutSocketID, NodeB, NodeBInSocketID));
	// Socket IDs are passed in reversed direction, it should return false.
	EXPECT_FALSE(Area->IsConnected(NodeA, NodeAInSocketID, NodeB, NodeBOutSocketID));

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, TryToDisconnect_WithReversedDirectionSocketIDs_DoesNotDisconnect)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();

	Node* NodeA = new Node();
	NodeA->AddSocket(new NodeSocket(NodeA, "EXECUTE", "in_A", NodeSocket::SocketFlow::Input));
	NodeA->AddSocket(new NodeSocket(NodeA, "EXECUTE", "out_A", NodeSocket::SocketFlow::Output));
	Area->AddNode(NodeA);

	Node* NodeB = new Node();
	NodeB->AddSocket(new NodeSocket(NodeB, "EXECUTE", "in_B", NodeSocket::SocketFlow::Input));
	NodeB->AddSocket(new NodeSocket(NodeB, "EXECUTE", "out_B", NodeSocket::SocketFlow::Output));
	Area->AddNode(NodeB);

	ASSERT_TRUE(Area->TryToConnect(NodeA, 0, NodeB, 0));
	ASSERT_EQ(Area->GetConnectionCount(), 1);

	FEUUID NodeAInSocketID = NodeA->GetSocketIDByIndex(0, NodeSocket::SocketFlow::Input);
	FEUUID NodeBOutSocketID = NodeB->GetSocketIDByIndex(0, NodeSocket::SocketFlow::Output);

	// Socket IDs are passed in reversed direction, it should return false.
	EXPECT_FALSE(Area->TryToDisconnect(NodeA, NodeAInSocketID, NodeB, NodeBOutSocketID));
	EXPECT_EQ(Area->GetConnectionCount(), 1);
	EXPECT_TRUE(Area->IsConnected(NodeA, NodeB));

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, TryToConnect_WithReversedDirectionSocketIDs_ReturnsFalse)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();

	Node* NodeA = new Node();
	NodeA->AddSocket(new NodeSocket(NodeA, "EXECUTE", "in_A", NodeSocket::SocketFlow::Input));
	NodeA->AddSocket(new NodeSocket(NodeA, "EXECUTE", "out_A", NodeSocket::SocketFlow::Output));
	Area->AddNode(NodeA);

	Node* NodeB = new Node();
	NodeB->AddSocket(new NodeSocket(NodeB, "EXECUTE", "in_B", NodeSocket::SocketFlow::Input));
	NodeB->AddSocket(new NodeSocket(NodeB, "EXECUTE", "out_B", NodeSocket::SocketFlow::Output));
	Area->AddNode(NodeB);

	ASSERT_EQ(Area->GetConnectionCount(), 0);

	FEUUID NodeAInSocketID = NodeA->GetSocketIDByIndex(0, NodeSocket::SocketFlow::Input);
	FEUUID NodeBOutSocketID = NodeB->GetSocketIDByIndex(0, NodeSocket::SocketFlow::Output);

	// Socket IDs are passed in reversed direction, it should return false.
	EXPECT_FALSE(Area->TryToConnect(NodeA, NodeAInSocketID, NodeB, NodeBOutSocketID));
	EXPECT_EQ(Area->GetConnectionCount(), 0);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, AddObjects_Twice_IsRejected)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();

	Node* NodeA = new Node();
	EXPECT_TRUE(Area->AddNode(NodeA));
	EXPECT_FALSE(Area->AddNode(NodeA));
	ASSERT_EQ(Area->GetNodeCount(), 1);

	GroupComment* GroupCommentA = new GroupComment();
	EXPECT_TRUE(Area->AddGroupComment(GroupCommentA));
	EXPECT_FALSE(Area->AddGroupComment(GroupCommentA));
	ASSERT_EQ(Area->GetGroupCommentCount(), 1);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, AddSelected_Reject_InAppropriateNode)
{
	NODE_SYSTEM.Clear();

	NodeArea* AreaA = NODE_SYSTEM.CreateNodeArea();
	NodeArea* AreaB = NODE_SYSTEM.CreateNodeArea();

	Node* NodeA = new Node();
	AreaA->AddNode(NodeA);

	EXPECT_FALSE(AreaB->AddSelected(NodeA));
	EXPECT_EQ(AreaB->GetSelected().size(), 0);

	Node* NodeB = new Node();
	EXPECT_FALSE(AreaB->AddSelected(NodeB));
	EXPECT_EQ(AreaB->GetSelected().size(), 0);
	
	// Destructor is private, so we need to add nodes to an area to be able to delete them.
	AreaB->AddNode(NodeB);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, Delete_SelectedNode_IsRemovedFromSelection)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Node* NodeA = new Node();
	Area->AddNode(NodeA);

	ASSERT_TRUE(Area->AddSelected(NodeA));
	ASSERT_EQ(Area->GetSelected().size(), 1);

	Area->Delete(NodeA);
	EXPECT_EQ(Area->GetSelected().size(), 0);

	NODE_SYSTEM.Clear();
}

namespace
{
	// A node that asks its area to delete it, as a node can do from its own context menu.
	class SelfDeletingNode : public Node
	{
	public:
		SelfDeletingNode(const bool bCouldBeDestroyed) : Node()
		{
			bCouldBeDestroyedByUser = bCouldBeDestroyed;
		}

		void RequestDeletion()
		{
			bShouldBeDestroyed = true;
		}
	};
}

TEST(NodeAreaGeneralTests, Update_NodeThatCanNotBeDestroyed_DoesNotBlockOtherRequestedDeletions)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(Area, nullptr);

	// The node that refuses its deletion is first in the area.
	SelfDeletingNode* PinnedNode = new SelfDeletingNode(false);
	ASSERT_TRUE(Area->AddNode(PinnedNode));
	SelfDeletingNode* DestroyableNode = new SelfDeletingNode(true);
	ASSERT_TRUE(Area->AddNode(DestroyableNode));
	const FEUUID PinnedNodeID = PinnedNode->GetID();
	const FEUUID DestroyableNodeID = DestroyableNode->GetID();

	PinnedNode->RequestDeletion();
	DestroyableNode->RequestDeletion();
	Area->Update();

	EXPECT_EQ(Area->GetNodeByID(DestroyableNodeID), nullptr);
	// A node that can not be destroyed by the user stays, also when it asks for its deletion.
	EXPECT_NE(Area->GetNodeByID(PinnedNodeID), nullptr);
	EXPECT_EQ(Area->GetNodeCount(), 1);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, AddSelected_Reject_InAppropriateGroupComment)
{
	NODE_SYSTEM.Clear();

	NodeArea* AreaA = NODE_SYSTEM.CreateNodeArea();
	NodeArea* AreaB = NODE_SYSTEM.CreateNodeArea();

	GroupComment* NewGroupComment = new GroupComment();
	AreaA->AddGroupComment(NewGroupComment);
	ASSERT_EQ(AreaA->GetGroupCommentCount(), 1);
	ASSERT_EQ(AreaB->GetGroupCommentCount(), 0);

	EXPECT_FALSE(AreaB->AddSelected(NewGroupComment));
	EXPECT_FALSE(AreaB->IsSelected(NewGroupComment));

	GroupComment* AnotherNewGroupComment = new GroupComment();
	EXPECT_FALSE(AreaA->AddSelected(AnotherNewGroupComment));
	EXPECT_FALSE(AreaB->IsSelected(AnotherNewGroupComment));

	delete AnotherNewGroupComment;
	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, Delete_GroupComment_IsRemovedFromSelection)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	GroupComment* NewGroupComment = new GroupComment();
	Area->AddGroupComment(NewGroupComment);

	ASSERT_TRUE(Area->AddSelected(NewGroupComment));
	EXPECT_TRUE(Area->IsSelected(NewGroupComment));

	Area->Delete(NewGroupComment);
	EXPECT_FALSE(Area->IsSelected(NewGroupComment));

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, AddNode_RejectNode_AlreadyInAnotherArea)
{
	NODE_SYSTEM.Clear();

	NodeArea* AreaA = NODE_SYSTEM.CreateNodeArea();
	NodeArea* AreaB = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(AreaA, nullptr);
	ASSERT_NE(AreaB, nullptr);

	Node* TestNode = new Node();
	AreaA->AddNode(TestNode);
	ASSERT_EQ(AreaA->GetNodeCount(), 1);
	ASSERT_EQ(AreaB->GetNodeCount(), 0);
	ASSERT_EQ(TestNode->GetParentArea(), AreaA);

	EXPECT_FALSE(AreaB->AddNode(TestNode));

	ASSERT_EQ(AreaA->GetNodeByID(TestNode->GetID()), TestNode);
	ASSERT_EQ(AreaB->GetNodeByID(TestNode->GetID()), nullptr);

	ASSERT_EQ(TestNode->GetParentArea(), AreaA);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, AddGroupComment_RejectGroupComment_AlreadyInAnotherArea)
{
	NODE_SYSTEM.Clear();

	NodeArea* AreaA = NODE_SYSTEM.CreateNodeArea();
	NodeArea* AreaB = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(AreaA, nullptr);
	ASSERT_NE(AreaB, nullptr);

	GroupComment* TestGroupComment = new GroupComment();
	AreaA->AddGroupComment(TestGroupComment);
	ASSERT_EQ(AreaA->GetGroupCommentCount(), 1);
	ASSERT_EQ(AreaB->GetGroupCommentCount(), 0);
	ASSERT_EQ(TestGroupComment->GetParentArea(), AreaA);

	EXPECT_FALSE(AreaB->AddGroupComment(TestGroupComment));

	ASSERT_EQ(AreaA->GetGroupCommentByID(TestGroupComment->GetID()), TestGroupComment);
	ASSERT_EQ(AreaB->GetGroupCommentByID(TestGroupComment->GetID()), nullptr);

	ASSERT_EQ(TestGroupComment->GetParentArea(), AreaA);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, AddSelected_Reject_InAppropriateRerouteNode)
{
	NODE_SYSTEM.Clear();

	NodeArea* AreaA = NODE_SYSTEM.CreateNodeArea();
	NodeArea* AreaB = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(AreaA, nullptr);
	ASSERT_NE(AreaB, nullptr);

	Node* NodeA = new Node();
	NodeA->AddSocket(new NodeSocket(NodeA, "TYPE_A", "out", NodeSocket::SocketFlow::Output));
	AreaA->AddNode(NodeA);

	Node* NodeB = new Node();
	NodeB->AddSocket(new NodeSocket(NodeB, "TYPE_A", "in", NodeSocket::SocketFlow::Input));
	AreaA->AddNode(NodeB);

	ASSERT_TRUE(AreaA->TryToConnect(NodeA, 0, NodeB, 0));
	RerouteNode* CrossAreaRerouteNode = AreaA->AddRerouteNodeToConnection(NodeA, 0, NodeB, 0, 0, ImVec2(100.0f, 100.0f));
	ASSERT_NE(CrossAreaRerouteNode, nullptr);
	ASSERT_EQ(AreaA->GetRerouteConnectionCount(), 1);

	EXPECT_FALSE(AreaB->AddSelected(CrossAreaRerouteNode));
	EXPECT_FALSE(AreaB->IsSelected(CrossAreaRerouteNode));
	EXPECT_FALSE(AreaA->IsSelected(CrossAreaRerouteNode));

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, Delete_Reject_InAppropriateRerouteNode)
{
	NODE_SYSTEM.Clear();

	NodeArea* AreaA = NODE_SYSTEM.CreateNodeArea();
	NodeArea* AreaB = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(AreaA, nullptr);
	ASSERT_NE(AreaB, nullptr);

	Node* NodeA = new Node();
	NodeA->AddSocket(new NodeSocket(NodeA, "TYPE_A", "out", NodeSocket::SocketFlow::Output));
	AreaA->AddNode(NodeA);

	Node* NodeB = new Node();
	NodeB->AddSocket(new NodeSocket(NodeB, "TYPE_A", "in", NodeSocket::SocketFlow::Input));
	AreaA->AddNode(NodeB);

	ASSERT_TRUE(AreaA->TryToConnect(NodeA, 0, NodeB, 0));
	RerouteNode* CrossAreaRerouteNode = AreaA->AddRerouteNodeToConnection(NodeA, 0, NodeB, 0, 0, ImVec2(100.0f, 100.0f));
	ASSERT_NE(CrossAreaRerouteNode, nullptr);
	ASSERT_EQ(AreaA->GetRerouteConnectionCount(), 1);

	EXPECT_FALSE(AreaB->DeleteRerouteNodeByID(CrossAreaRerouteNode->GetID()));
	EXPECT_EQ(AreaA->GetRerouteConnectionCount(), 1);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, DeleteRerouteNodeByID_ValidStaleAndUnknownIDs)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(Area, nullptr);

	Node* NodeA = new Node();
	NodeA->AddSocket(new NodeSocket(NodeA, "TYPE_A", "out", NodeSocket::SocketFlow::Output));
	Area->AddNode(NodeA);

	Node* NodeB = new Node();
	NodeB->AddSocket(new NodeSocket(NodeB, "TYPE_A", "in", NodeSocket::SocketFlow::Input));
	Area->AddNode(NodeB);

	ASSERT_TRUE(Area->TryToConnect(NodeA, 0, NodeB, 0));

	// Three reroutes so the deletion exercises the middle-of-chain relink.
	RerouteNode* FirstReroute = Area->AddRerouteNodeToConnection(NodeA, 0, NodeB, 0, 0, ImVec2(100.0f, 100.0f));
	ASSERT_NE(FirstReroute, nullptr);
	RerouteNode* MiddleReroute = Area->AddRerouteNodeToConnection(NodeA, 0, NodeB, 0, 1, ImVec2(200.0f, 100.0f));
	ASSERT_NE(MiddleReroute, nullptr);
	RerouteNode* LastReroute = Area->AddRerouteNodeToConnection(NodeA, 0, NodeB, 0, 2, ImVec2(300.0f, 100.0f));
	ASSERT_NE(LastReroute, nullptr);
	ASSERT_EQ(Area->GetRerouteConnectionCount(), 3);

	const FEUUID MiddleRerouteID = MiddleReroute->GetID();

	EXPECT_TRUE(Area->DeleteRerouteNodeByID(MiddleRerouteID));
	EXPECT_EQ(Area->GetRerouteConnectionCount(), 2);

	// The same ID is now stale, the lookup fails and nothing is freed or relinked twice.
	EXPECT_FALSE(Area->DeleteRerouteNodeByID(MiddleRerouteID));
	EXPECT_EQ(Area->GetRerouteConnectionCount(), 2);

	// Unknown IDs are rejected the same way.
	EXPECT_FALSE(Area->DeleteRerouteNodeByID(GenerateID()));
	EXPECT_EQ(Area->GetRerouteConnectionCount(), 2);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, SocketToPosition_InvalidInputs_DoNotCrash)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(Area, nullptr);

	Node* NodeA = new Node();
	NodeA->AddSocket(new NodeSocket(NodeA, "TYPE_A", "out", NodeSocket::SocketFlow::Output));
	Area->AddNode(NodeA);

	Area->SocketToPosition(nullptr, GenerateID());
	Area->SocketToPosition(NodeA, GenerateID());
	Area->SocketToPosition(NodeA, FEUUID());

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, SaveNodesToFile_OpenFailure_DoesNotLeakArea)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(Area, nullptr);
	Node* NodeToSave = new Node();
	ASSERT_TRUE(Area->AddNode(NodeToSave));

	const size_t AreaCountBefore = NODE_SYSTEM.GetNodeAreaCount();

	// Path inside a non-existent directory, so std::ofstream::open fails.
	const std::string UnwritablePath = "__no_such_dir__/SaveNodesToFile_OpenFailure.json";
	EXPECT_FALSE(Area->SaveNodesToFile(UnwritablePath, std::vector<Node*>{ NodeToSave }));

	// No phantom area should remain registered after the failed save.
	EXPECT_EQ(NODE_SYSTEM.GetNodeAreaCount(), AreaCountBefore);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, GetRenderedViewCenter_NeverRenderedArea_UsesAreaSize)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(Area, nullptr);

	ImVec2 Center = Area->GetRenderedViewCenter();
	EXPECT_EQ(Center.x, Area->GetSize().x / 2.0f);
	EXPECT_EQ(Center.y, Area->GetSize().y / 2.0f);

	Area->SetSize(ImVec2(800.0f, 600.0f));
	Area->SetRenderOffset(ImVec2(100.0f, 50.0f));
	Area->SetZoomFactor(2.0f);

	Center = Area->GetRenderedViewCenter();
	EXPECT_EQ(Center.x, 150.0f);
	EXPECT_EQ(Center.y, 125.0f);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, GetRenderedViewCenter_NeverRenderedArea_OutsideOfFrame_UsesAreaSize)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(Area, nullptr);

	ImGuiContext* PreviousContext = ImGui::GetCurrentContext();
	ImGuiContext* TemporaryContext = ImGui::CreateContext();
	ImGui::SetCurrentContext(TemporaryContext);

	const ImVec2 Center = Area->GetRenderedViewCenter();

	ImGui::DestroyContext(TemporaryContext);
	ImGui::SetCurrentContext(PreviousContext);

	EXPECT_EQ(Center.x, Area->GetSize().x / 2.0f);
	EXPECT_EQ(Center.y, Area->GetSize().y / 2.0f);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, CopySelectedToText_NothingSelected_ReturnsEmptyText)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(Area, nullptr);
	ASSERT_TRUE(Area->AddNode(new Node()));

	EXPECT_TRUE(Area->CopySelectedToText().empty());
	EXPECT_TRUE(Area->CutSelectedToText().empty());

	EXPECT_EQ(Area->GetNodeCount(), 1);
	// Area that is used to make the text should not stay in the system.
	EXPECT_EQ(NODE_SYSTEM.GetNodeAreaCount(), 1);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, CopySelectedToText_PasteFromText_PastesAndSelectsCopies)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(Area, nullptr);

	Node* FirstNode = new Node();
	FirstNode->SetName("First");
	FirstNode->SetPosition(ImVec2(100.0f, 100.0f));
	FirstNode->AddSocket(new NodeSocket(FirstNode, "TYPE_A", "Out", NodeSocket::SocketFlow::Output));
	ASSERT_TRUE(Area->AddNode(FirstNode));

	Node* SecondNode = new Node();
	SecondNode->SetName("Second");
	SecondNode->SetPosition(ImVec2(400.0f, 250.0f));
	SecondNode->AddSocket(new NodeSocket(SecondNode, "TYPE_A", "In", NodeSocket::SocketFlow::Input));
	ASSERT_TRUE(Area->AddNode(SecondNode));

	Node* NotSelectedNode = new Node();
	NotSelectedNode->SetName("NotSelected");
	ASSERT_TRUE(Area->AddNode(NotSelectedNode));

	ASSERT_TRUE(Area->TryToConnect(FirstNode, 0, SecondNode, 0));
	ASSERT_TRUE(Area->AddSelected(FirstNode));
	ASSERT_TRUE(Area->AddSelected(SecondNode));

	const std::string CopiedText = Area->CopySelectedToText();
	ASSERT_FALSE(CopiedText.empty());

	// Copy does not change the area or the system.
	EXPECT_EQ(Area->GetNodeCount(), 3);
	EXPECT_EQ(Area->GetConnectionCount(), 1);
	EXPECT_EQ(Area->GetSelected().size(), 2);
	EXPECT_EQ(NODE_SYSTEM.GetNodeAreaCount(), 1);

	ASSERT_TRUE(Area->PasteFromText(CopiedText));
	EXPECT_EQ(Area->GetNodeCount(), 5);
	EXPECT_EQ(Area->GetConnectionCount(), 2);
	EXPECT_EQ(NODE_SYSTEM.GetNodeAreaCount(), 1);

	// Only pasted nodes are selected.
	EXPECT_FALSE(Area->IsSelected(FirstNode));
	EXPECT_FALSE(Area->IsSelected(SecondNode));
	const std::vector<Node*> PastedNodes = Area->GetSelected();
	ASSERT_EQ(PastedNodes.size(), 2);

	Node* PastedFirstNode = PastedNodes[0]->GetName() == "First" ? PastedNodes[0] : PastedNodes[1];
	Node* PastedSecondNode = PastedNodes[0]->GetName() == "Second" ? PastedNodes[0] : PastedNodes[1];
	ASSERT_EQ(PastedFirstNode->GetName(), "First");
	ASSERT_EQ(PastedSecondNode->GetName(), "Second");

	EXPECT_NE(PastedFirstNode->GetID(), FirstNode->GetID());
	EXPECT_NE(PastedSecondNode->GetID(), SecondNode->GetID());
	EXPECT_TRUE(Area->IsConnected(PastedFirstNode, 0, PastedSecondNode, 0));
	EXPECT_TRUE(Area->IsConnected(FirstNode, 0, SecondNode, 0));

	// Pasted nodes are moved together, so they keep their layout.
	const ImVec2 OriginalOffset = SecondNode->GetPosition() - FirstNode->GetPosition();
	const ImVec2 PastedOffset = PastedSecondNode->GetPosition() - PastedFirstNode->GetPosition();
	EXPECT_EQ(PastedOffset.x, OriginalOffset.x);
	EXPECT_EQ(PastedOffset.y, OriginalOffset.y);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, PasteFromText_IntoAnotherArea_KeepsSourceArea)
{
	NODE_SYSTEM.Clear();

	NodeArea* SourceArea = NODE_SYSTEM.CreateNodeArea();
	NodeArea* TargetArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(SourceArea, nullptr);
	ASSERT_NE(TargetArea, nullptr);

	Node* FirstNode = new Node();
	FirstNode->AddSocket(new NodeSocket(FirstNode, "TYPE_A", "Out", NodeSocket::SocketFlow::Output));
	ASSERT_TRUE(SourceArea->AddNode(FirstNode));

	Node* SecondNode = new Node();
	SecondNode->AddSocket(new NodeSocket(SecondNode, "TYPE_A", "In", NodeSocket::SocketFlow::Input));
	ASSERT_TRUE(SourceArea->AddNode(SecondNode));

	ASSERT_TRUE(SourceArea->TryToConnect(FirstNode, 0, SecondNode, 0));
	ASSERT_TRUE(SourceArea->AddSelected(FirstNode));
	ASSERT_TRUE(SourceArea->AddSelected(SecondNode));

	const std::string CopiedText = SourceArea->CopySelectedToText();
	ASSERT_FALSE(CopiedText.empty());
	ASSERT_TRUE(TargetArea->PasteFromText(CopiedText));

	EXPECT_EQ(TargetArea->GetNodeCount(), 2);
	EXPECT_EQ(TargetArea->GetConnectionCount(), 1);
	EXPECT_EQ(TargetArea->GetSelected().size(), 2);

	EXPECT_EQ(SourceArea->GetNodeCount(), 2);
	EXPECT_EQ(SourceArea->GetConnectionCount(), 1);
	EXPECT_EQ(SourceArea->GetSelected().size(), 2);
	EXPECT_EQ(NODE_SYSTEM.GetNodeAreaCount(), 2);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, CutSelectedToText_RemovesSelectedElements_PasteFromTextRestoresThem)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(Area, nullptr);

	Node* FirstNode = new Node();
	FirstNode->SetPosition(ImVec2(100.0f, 100.0f));
	FirstNode->AddSocket(new NodeSocket(FirstNode, "TYPE_A", "Out", NodeSocket::SocketFlow::Output));
	ASSERT_TRUE(Area->AddNode(FirstNode));

	Node* SecondNode = new Node();
	SecondNode->SetPosition(ImVec2(400.0f, 100.0f));
	SecondNode->AddSocket(new NodeSocket(SecondNode, "TYPE_A", "In", NodeSocket::SocketFlow::Input));
	ASSERT_TRUE(Area->AddNode(SecondNode));

	Node* NotSelectedNode = new Node();
	NotSelectedNode->SetPosition(ImVec2(100.0f, 400.0f));
	ASSERT_TRUE(Area->AddNode(NotSelectedNode));
	const FEUUID NotSelectedNodeID = NotSelectedNode->GetID();

	// Comment does not hold any node.
	GroupComment* Comment = new GroupComment();
	Comment->SetCaption("Cut comment");
	Comment->SetPosition(ImVec2(2000.0f, 2000.0f));
	Comment->SetSize(ImVec2(200.0f, 200.0f));
	ASSERT_TRUE(Area->AddGroupComment(Comment));

	ASSERT_TRUE(Area->TryToConnect(FirstNode, 0, SecondNode, 0));
	ASSERT_TRUE(Area->AddSelected(FirstNode));
	ASSERT_TRUE(Area->AddSelected(SecondNode));
	ASSERT_TRUE(Area->AddSelected(Comment));

	const std::string CutText = Area->CutSelectedToText();
	ASSERT_FALSE(CutText.empty());

	EXPECT_EQ(Area->GetNodeCount(), 1);
	EXPECT_NE(Area->GetNodeByID(NotSelectedNodeID), nullptr);
	EXPECT_EQ(Area->GetConnectionCount(), 0);
	EXPECT_EQ(Area->GetGroupCommentCount(), 0);
	EXPECT_EQ(Area->GetSelected().size(), 0);

	// Nothing is selected now, so there is nothing more to cut.
	EXPECT_TRUE(Area->CutSelectedToText().empty());

	ASSERT_TRUE(Area->PasteFromText(CutText));
	EXPECT_EQ(Area->GetNodeCount(), 3);
	EXPECT_EQ(Area->GetConnectionCount(), 1);
	ASSERT_EQ(Area->GetGroupCommentCount(), 1);
	EXPECT_EQ(Area->GetSelected().size(), 2);

	const std::vector<GroupComment*> PastedComments = Area->GetGroupCommentsByName("Cut comment");
	ASSERT_EQ(PastedComments.size(), 1);
	EXPECT_TRUE(Area->IsSelected(PastedComments[0]));

	NODE_SYSTEM.Clear();
}

// Could not be copied by user, but could be destroyed.
class NotCopyableByUserNode : public Node
{
public:
	NotCopyableByUserNode() : Node()
	{
		bCouldBeCopiedByUser = false;
	}
};

TEST(NodeAreaGeneralTests, CopyAndCutSelectedToText_NotCopyableNodeSelected_SkipsIt)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	NodeArea* TargetArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(Area, nullptr);
	ASSERT_NE(TargetArea, nullptr);

	Node* NotCopyableNode = new NotCopyableByUserNode();
	ASSERT_TRUE(Area->AddNode(NotCopyableNode));
	const FEUUID NotCopyableNodeID = NotCopyableNode->GetID();

	// Only not copyable node is selected.
	ASSERT_TRUE(Area->AddSelected(NotCopyableNode));
	EXPECT_TRUE(Area->CopySelectedToText().empty());
	EXPECT_TRUE(Area->CutSelectedToText().empty());
	EXPECT_EQ(Area->GetNodeCount(), 1);

	Node* OrdinaryNode = new Node();
	OrdinaryNode->SetName("Ordinary");
	ASSERT_TRUE(Area->AddNode(OrdinaryNode));
	ASSERT_TRUE(Area->AddSelected(OrdinaryNode));

	const std::string CopiedText = Area->CopySelectedToText();
	ASSERT_FALSE(CopiedText.empty());
	ASSERT_TRUE(TargetArea->PasteFromText(CopiedText));
	ASSERT_EQ(TargetArea->GetNodeCount(), 1);
	EXPECT_EQ(TargetArea->GetNodesByName("Ordinary").size(), 1);

	// Cut removes only the node that is in the text.
	const std::string CutText = Area->CutSelectedToText();
	ASSERT_FALSE(CutText.empty());
	EXPECT_EQ(Area->GetNodeCount(), 1);
	EXPECT_NE(Area->GetNodeByID(NotCopyableNodeID), nullptr);

	// Not copyable node is still selected, but there is nothing left to cut or copy.
	EXPECT_TRUE(Area->IsSelected(Area->GetNodeByID(NotCopyableNodeID)));
	EXPECT_TRUE(Area->CutSelectedToText().empty());
	EXPECT_TRUE(Area->CopySelectedToText().empty());

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, CutSelectedToText_NodeThatCanNotBeDestroyedSelected_StaysInAreaAndOutOfText)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	NodeArea* TargetArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(Area, nullptr);
	ASSERT_NE(TargetArea, nullptr);

	// CustomNode may be copied, but not destroyed by the user.
	Node* NotDestroyableNode = new CustomNode();
	ASSERT_TRUE(Area->AddNode(NotDestroyableNode));
	Node* OrdinaryNode = new Node();
	OrdinaryNode->SetName("Ordinary");
	ASSERT_TRUE(Area->AddNode(OrdinaryNode));
	ASSERT_TRUE(Area->AddSelected(NotDestroyableNode));
	ASSERT_TRUE(Area->AddSelected(OrdinaryNode));

	const std::string CutText = Area->CutSelectedToText();
	ASSERT_FALSE(CutText.empty());
	EXPECT_EQ(Area->GetNodeCount(), 1);
	EXPECT_TRUE(Area->IsSelected(NotDestroyableNode));

	// The text holds only what the cut removed.
	ASSERT_TRUE(TargetArea->PasteFromText(CutText));
	EXPECT_EQ(TargetArea->GetNodeCount(), 1);
	EXPECT_EQ(TargetArea->GetNodesByName("Ordinary").size(), 1);

	// Ctrl+X cuts on every frame while the keys are held, so a second cut must not replace the text.
	EXPECT_TRUE(Area->CutSelectedToText().empty());
	EXPECT_FALSE(Area->CopySelectedToText().empty());

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, PasteFromText_IncorrectText_ReturnsFalse_AndKeepsArea)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(Area, nullptr);

	Node* FirstNode = new Node();
	ASSERT_TRUE(Area->AddNode(FirstNode));
	ASSERT_TRUE(Area->AddSelected(FirstNode));

	EXPECT_FALSE(Area->PasteFromText(""));
	EXPECT_FALSE(Area->PasteFromText("Not a JSON"));
	EXPECT_FALSE(Area->PasteFromText("[1, 2, 3]"));

	EXPECT_EQ(Area->GetNodeCount(), 1);
	EXPECT_TRUE(Area->IsSelected(FirstNode));
	EXPECT_EQ(NODE_SYSTEM.GetNodeAreaCount(), 1);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, PasteFromText_TextWithNothingToPaste_ReturnsFalse)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(Area, nullptr);
	ASSERT_TRUE(Area->AddNode(new Node()));

	EXPECT_FALSE(Area->PasteFromText("{\"Nodes\":null}"));
	EXPECT_FALSE(Area->PasteFromText("{\"Nodes\":{}}"));
	EXPECT_FALSE(Area->PasteFromText("{\"Nodes\":{\"0\":{\"NodeType\":\"TypeThatIsNotRegistered\"}}}"));

	EXPECT_EQ(Area->GetNodeCount(), 1);
	EXPECT_EQ(Area->GetGroupCommentCount(), 0);
	EXPECT_EQ(NODE_SYSTEM.GetNodeAreaCount(), 1);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, CopyAndCutSelectedToText_NodeThatIsNotCopied_ReturnEmptyText)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(Area, nullptr);

	// Copy of DivergentCopyNode has other socket count, so it is not copied.
	Node* NotCopiedNode = NODE_FACTORY.CreateNode("DivergentCopyNode");
	ASSERT_NE(NotCopiedNode, nullptr);
	ASSERT_TRUE(Area->AddNode(NotCopiedNode));
	ASSERT_TRUE(Area->AddSelected(NotCopiedNode));

	EXPECT_TRUE(Area->CopySelectedToText().empty());
	EXPECT_TRUE(Area->CutSelectedToText().empty());

	// Node that is not in the text should not be removed by cut.
	EXPECT_EQ(Area->GetNodeCount(), 1);
	EXPECT_EQ(NODE_SYSTEM.GetNodeAreaCount(), 1);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, PasteFromText_IntoEmptyArea_PlacesElementsAroundViewCenter)
{
	NODE_SYSTEM.Clear();

	NodeArea* SourceArea = NODE_SYSTEM.CreateNodeArea();
	NodeArea* TargetArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(SourceArea, nullptr);
	ASSERT_NE(TargetArea, nullptr);

	Node* NodeToCopy = new Node();
	NodeToCopy->SetPosition(ImVec2(100.0f, 100.0f));
	ASSERT_TRUE(SourceArea->AddNode(NodeToCopy));

	// Comment does not hold the node.
	GroupComment* Comment = new GroupComment();
	Comment->SetPosition(ImVec2(2000.0f, 2000.0f));
	Comment->SetSize(ImVec2(200.0f, 200.0f));
	ASSERT_TRUE(SourceArea->AddGroupComment(Comment));

	ASSERT_TRUE(SourceArea->AddSelected(NodeToCopy));
	ASSERT_TRUE(SourceArea->AddSelected(Comment));

	ASSERT_TRUE(TargetArea->PasteFromText(SourceArea->CopySelectedToText()));
	ASSERT_EQ(TargetArea->GetNodeCount(), 1);
	ASSERT_EQ(TargetArea->GetGroupCommentCount(), 1);

	const ImVec2 PastedCenter = TargetArea->GetAllElementsAABBCenter() - TargetArea->GetRenderOffset();
	const ImVec2 ViewCenter = TargetArea->GetRenderedViewCenter();
	EXPECT_FLOAT_EQ(PastedCenter.x, ViewCenter.x);
	EXPECT_FLOAT_EQ(PastedCenter.y, ViewCenter.y);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, PasteFromText_ConnectionWithRerouteNode_MovesAndSelectsPastedRerouteNode)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(Area, nullptr);

	Node* FirstNode = new Node();
	FirstNode->SetName("First");
	FirstNode->SetPosition(ImVec2(100.0f, 100.0f));
	FirstNode->AddSocket(new NodeSocket(FirstNode, "TYPE_A", "Out", NodeSocket::SocketFlow::Output));
	ASSERT_TRUE(Area->AddNode(FirstNode));

	Node* SecondNode = new Node();
	SecondNode->SetName("Second");
	SecondNode->SetPosition(ImVec2(400.0f, 250.0f));
	SecondNode->AddSocket(new NodeSocket(SecondNode, "TYPE_A", "In", NodeSocket::SocketFlow::Input));
	ASSERT_TRUE(Area->AddNode(SecondNode));

	ASSERT_TRUE(Area->TryToConnect(FirstNode, 0, SecondNode, 0));
	RerouteNode* Reroute = Area->AddRerouteNodeToConnection(FirstNode, 0, SecondNode, 0, 0, ImVec2(300.0f, 50.0f));
	ASSERT_NE(Reroute, nullptr);

	ASSERT_TRUE(Area->AddSelected(FirstNode));
	ASSERT_TRUE(Area->AddSelected(SecondNode));

	const std::string CopiedText = Area->CopySelectedToText();
	ASSERT_FALSE(CopiedText.empty());
	ASSERT_TRUE(Area->PasteFromText(CopiedText));
	ASSERT_EQ(Area->GetRerouteConnectionCount(), 2);

	const std::vector<Node*> PastedNodes = Area->GetSelected();
	ASSERT_EQ(PastedNodes.size(), 2);
	Node* PastedFirstNode = PastedNodes[0]->GetName() == "First" ? PastedNodes[0] : PastedNodes[1];
	Node* PastedSecondNode = PastedNodes[0]->GetName() == "Second" ? PastedNodes[0] : PastedNodes[1];
	ASSERT_EQ(PastedFirstNode->GetName(), "First");
	ASSERT_EQ(PastedSecondNode->GetName(), "Second");

	// Reroute node is moved together with the nodes.
	const std::vector<std::pair<ImVec2, ImVec2>> OriginalSegments = Area->GetConnectionSegments(FirstNode, 0, SecondNode, 0);
	const std::vector<std::pair<ImVec2, ImVec2>> PastedSegments = Area->GetConnectionSegments(PastedFirstNode, 0, PastedSecondNode, 0);
	ASSERT_EQ(OriginalSegments.size(), 2);
	ASSERT_EQ(PastedSegments.size(), 2);

	const ImVec2 NodeShift = PastedFirstNode->GetPosition() - FirstNode->GetPosition();
	const ImVec2 RerouteShift = PastedSegments[0].second - OriginalSegments[0].second;
	EXPECT_NE(NodeShift.x, 0.0f);
	EXPECT_EQ(RerouteShift.x, NodeShift.x);
	EXPECT_EQ(RerouteShift.y, NodeShift.y);

	// Comment is used only to get reroute nodes of the area.
	GroupComment* Comment = new GroupComment();
	Comment->SetPosition(ImVec2(-10000.0f, -10000.0f));
	Comment->SetSize(ImVec2(20000.0f, 20000.0f));
	ASSERT_TRUE(Area->AddGroupComment(Comment));

	const std::vector<RerouteNode*> AllRerouteNodes = Area->GetRerouteNodesInGroupComment(Comment);
	ASSERT_EQ(AllRerouteNodes.size(), 2);
	RerouteNode* PastedReroute = AllRerouteNodes[0] == Reroute ? AllRerouteNodes[1] : AllRerouteNodes[0];
	ASSERT_NE(PastedReroute, Reroute);
	EXPECT_TRUE(Area->IsSelected(PastedReroute));
	EXPECT_FALSE(Area->IsSelected(Reroute));

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGeneralTests, CopyCutPasteClipboard_ImGuiClipboard_WritesOnlyWhenSomethingIsCopied)
{
	NODE_SYSTEM.Clear();

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	NodeArea* TargetArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(Area, nullptr);
	ASSERT_NE(TargetArea, nullptr);

	Node* NotCopyableNode = new NotCopyableByUserNode();
	ASSERT_TRUE(Area->AddNode(NotCopyableNode));

	Node* OrdinaryNode = new Node();
	OrdinaryNode->SetName("Ordinary");
	ASSERT_TRUE(Area->AddNode(OrdinaryNode));

	// Clipboard of the temporary context is kept in memory, the system clipboard is not used.
	static std::string ClipboardText;
	ImGuiContext* PreviousContext = ImGui::GetCurrentContext();
	ImGuiContext* TemporaryContext = ImGui::CreateContext();
	ImGui::SetCurrentContext(TemporaryContext);
	ImGui::GetPlatformIO().Platform_SetClipboardTextFn = [](ImGuiContext*, const char* Text) { ClipboardText = Text; };
	ImGui::GetPlatformIO().Platform_GetClipboardTextFn = [](ImGuiContext*) { return ClipboardText.c_str(); };

	ClipboardText = "Not changed";
	EXPECT_TRUE(Area->AddSelected(NotCopyableNode));
	EXPECT_FALSE(Area->CopySelectedToClipboard());
	EXPECT_FALSE(Area->CutSelectedToClipboard());
	EXPECT_EQ(ClipboardText, "Not changed");
	EXPECT_EQ(Area->GetNodeCount(), 2);

	EXPECT_TRUE(Area->AddSelected(OrdinaryNode));
	EXPECT_TRUE(Area->CopySelectedToClipboard());
	EXPECT_NE(ClipboardText, "Not changed");
	EXPECT_EQ(Area->GetNodeCount(), 2);

	EXPECT_TRUE(TargetArea->PasteFromClipboard());
	EXPECT_EQ(TargetArea->GetNodeCount(), 1);
	EXPECT_EQ(TargetArea->GetNodesByName("Ordinary").size(), 1);

	// Cut removes only the node that is in the clipboard.
	ClipboardText = "Not changed";
	EXPECT_TRUE(Area->CutSelectedToClipboard());
	EXPECT_NE(ClipboardText, "Not changed");
	EXPECT_EQ(Area->GetNodeCount(), 1);
	EXPECT_TRUE(Area->IsSelected(NotCopyableNode));

	// Not copyable node is still selected, text of the previous cut should stay in the clipboard.
	const std::string TextOfCut = ClipboardText;
	EXPECT_FALSE(Area->CutSelectedToClipboard());
	EXPECT_EQ(ClipboardText, TextOfCut);

	EXPECT_TRUE(TargetArea->PasteFromClipboard());
	EXPECT_EQ(TargetArea->GetNodeCount(), 2);

	ClipboardText = "Not a JSON";
	EXPECT_FALSE(TargetArea->PasteFromClipboard());
	EXPECT_EQ(TargetArea->GetNodeCount(), 2);

	ImGui::DestroyContext(TemporaryContext);
	ImGui::SetCurrentContext(PreviousContext);

	NODE_SYSTEM.Clear();
}