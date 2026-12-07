#include "GroupCommentTests.h"
using namespace VisNodeSys;

TEST(GroupComment, CreateAndDelete)
{
	NODE_SYSTEM.Clear();

	NodeArea* NodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(NodeArea, nullptr);

	GroupComment* Comment = new GroupComment();
	EXPECT_NE(Comment, nullptr);

	EXPECT_EQ(NodeArea->GetGroupCommentCount(), 0);
	NodeArea->AddGroupComment(Comment);
	EXPECT_EQ(NodeArea->GetGroupCommentCount(), 1);

	NodeArea->Delete(Comment);
	EXPECT_EQ(NodeArea->GetGroupCommentCount(), 0);

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGroupComment, GetNodesInComment)
{
	NODE_SYSTEM.Clear();

	NodeArea* NodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(NodeArea, nullptr);

	GroupComment* Comment = new GroupComment();
	EXPECT_NE(Comment, nullptr);
	Comment->SetPosition(ImVec2(0.0f, 0.0f));
	Comment->SetSize(ImVec2(200.0f, 200.0f));
	Comment->SetCaption("Group of some nodes");
	NodeArea->AddGroupComment(Comment);
	std::vector<Node*> NodesInGroupComment = NodeArea->GetNodesInGroupComment(Comment);
	EXPECT_EQ(NodesInGroupComment.size(), 0);

	std::vector<Node*> NodesOutsideComment;
	std::vector<Node*> NodesInsideComment;
	std::vector<Node*> NodesPartiallyInsideComment;

	// That node is fully outside the comment.
	Node* NewNode = new Node();
	NewNode->SetPosition(ImVec2(300.0f, 250.0f));
	NewNode->SetSize(ImVec2(50.0f, 50.0f));
	NodeArea->AddNode(NewNode);
	NodesOutsideComment.push_back(NewNode);

	NewNode = new Node();
	NewNode->SetPosition(ImVec2(-300.0f, -250.0f));
	NewNode->SetSize(ImVec2(150.0f, 80.0f));
	NodeArea->AddNode(NewNode);
	NodesOutsideComment.push_back(NewNode);

	// That node is fully inside the comment.
	NewNode = new Node();
	NewNode->SetPosition(ImVec2(10.0f, 10.0f));
	NewNode->SetSize(ImVec2(50.0f, 50.0f));
	NodeArea->AddNode(NewNode);
	NodesInsideComment.push_back(NewNode);

	NewNode = new Node();
	NewNode->SetPosition(ImVec2(150.0f, 150.0f));
	NewNode->SetSize(ImVec2(50.0f, 50.0f));
	NodeArea->AddNode(NewNode);
	NodesInsideComment.push_back(NewNode);

	// That node is partially inside the comment.
	NewNode = new Node();
	NewNode->SetPosition(ImVec2(150.0f, 150.0f));
	NewNode->SetSize(ImVec2(60.0f, 60.0f));
	NodeArea->AddNode(NewNode);
	NodesPartiallyInsideComment.push_back(NewNode);

	NewNode = new Node();
	NewNode->SetPosition(ImVec2(-150.0f, -150.0f));
	NewNode->SetSize(ImVec2(70.0f, 160.0f));
	NodeArea->AddNode(NewNode);
	NodesPartiallyInsideComment.push_back(NewNode);


	NodesInGroupComment = NodeArea->GetNodesInGroupComment(Comment);
	EXPECT_EQ(NodesInGroupComment.size(), NodesInsideComment.size());

	for (size_t i = 0; i < NodesOutsideComment.size(); i++)
	{
		for (size_t j = 0; j < NodesInGroupComment.size(); j++)
		{
			EXPECT_NE(NodesOutsideComment[i]->GetID(), NodesInGroupComment[j]->GetID());
		}
	}

	for (size_t i = 0; i < NodesInsideComment.size(); i++)
	{
		bool bFound = false;
		for (size_t j = 0; j < NodesInGroupComment.size(); j++)
		{
			if (NodesInsideComment[i]->GetID() == NodesInGroupComment[j]->GetID())
			{
				bFound = true;
				break;
			}
		}

		EXPECT_TRUE(bFound);
	}

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGroupComment, GetCommentsInComment)
{
	NODE_SYSTEM.Clear();

	NodeArea* NodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(NodeArea, nullptr);

	GroupComment* Comment = new GroupComment();
	EXPECT_NE(Comment, nullptr);
	Comment->SetPosition(ImVec2(0.0f, 0.0f));
	Comment->SetSize(ImVec2(200.0f, 200.0f));
	Comment->SetCaption("Group of some nodes");
	NodeArea->AddGroupComment(Comment);
	std::vector<GroupComment*> CommentsInGroupComment = NodeArea->GetGroupCommentsInGroupComment(Comment);
	EXPECT_EQ(CommentsInGroupComment.size(), 0);

	std::vector<GroupComment*> CommentsOutsideComment;
	std::vector<GroupComment*> CommentsInsideComment;
	std::vector<GroupComment*> CommentsPartiallyInsideComment;

	// That comment is fully outside the comment.
	GroupComment* NewComment = new GroupComment();
	NewComment->SetPosition(ImVec2(300.0f, 250.0f));
	NewComment->SetSize(ImVec2(50.0f, 50.0f));
	NodeArea->AddGroupComment(NewComment);
	CommentsOutsideComment.push_back(NewComment);

	NewComment = new GroupComment();
	NewComment->SetPosition(ImVec2(-300.0f, -250.0f));
	NewComment->SetSize(ImVec2(150.0f, 80.0f));
	NodeArea->AddGroupComment(NewComment);
	CommentsOutsideComment.push_back(NewComment);

	// That comment is fully inside the comment.
	NewComment = new GroupComment();
	NewComment->SetPosition(ImVec2(10.0f, 10.0f));
	NewComment->SetSize(ImVec2(50.0f, 50.0f));
	NodeArea->AddGroupComment(NewComment);
	CommentsInsideComment.push_back(NewComment);

	NewComment = new GroupComment();
	NewComment->SetPosition(ImVec2(150.0f, 150.0f));
	NewComment->SetSize(ImVec2(50.0f, 50.0f));
	NodeArea->AddGroupComment(NewComment);
	CommentsInsideComment.push_back(NewComment);

	// That comment is partially inside the comment.
	NewComment = new GroupComment();
	NewComment->SetPosition(ImVec2(150.0f, 150.0f));
	NewComment->SetSize(ImVec2(60.0f, 60.0f));
	NodeArea->AddGroupComment(NewComment);
	CommentsPartiallyInsideComment.push_back(NewComment);

	NewComment = new GroupComment();
	NewComment->SetPosition(ImVec2(-150.0f, -150.0f));
	NewComment->SetSize(ImVec2(70.0f, 160.0f));
	NodeArea->AddGroupComment(NewComment);
	CommentsPartiallyInsideComment.push_back(NewComment);


	CommentsInGroupComment = NodeArea->GetGroupCommentsInGroupComment(Comment);
	EXPECT_EQ(CommentsInGroupComment.size(), CommentsInsideComment.size());

	for (size_t i = 0; i < CommentsOutsideComment.size(); i++)
	{
		for (size_t j = 0; j < CommentsInGroupComment.size(); j++)
		{
			EXPECT_NE(CommentsOutsideComment[i]->GetID(), CommentsInGroupComment[j]->GetID());
		}
	}

	for (size_t i = 0; i < CommentsInsideComment.size(); i++)
	{
		bool bFound = false;
		for (size_t j = 0; j < CommentsInGroupComment.size(); j++)
		{
			if (CommentsInsideComment[i]->GetID() == CommentsInGroupComment[j]->GetID())
			{
				bFound = true;
				break;
			}
		}

		EXPECT_TRUE(bFound);
	}

	NODE_SYSTEM.Clear();
}

TEST(NodeAreaGroupComment, MoveWithElements)
{
	NODE_SYSTEM.Clear();

	NodeArea* NodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(NodeArea, nullptr);

	GroupComment* Comment = new GroupComment();
	EXPECT_NE(Comment, nullptr);
	Comment->SetPosition(ImVec2(0.0f, 0.0f));
	Comment->SetSize(ImVec2(200.0f, 200.0f));
	Comment->SetCaption("Group of some nodes");
	Comment->SetMoveElementsWithComment(true);
	NodeArea->AddGroupComment(Comment);
	std::vector<Node*> NodesInGroupComment = NodeArea->GetNodesInGroupComment(Comment);
	EXPECT_EQ(NodesInGroupComment.size(), 0);

	std::vector<Node*> NodesOutsideComment;
	std::vector<Node*> NodesInsideComment;
	std::vector<Node*> NodesPartiallyInsideComment;

	// That node is fully outside the comment.
	Node* NewNode = new Node();
	NewNode->SetPosition(ImVec2(300.0f, 250.0f));
	NewNode->SetSize(ImVec2(50.0f, 50.0f));
	NodeArea->AddNode(NewNode);
	NodesOutsideComment.push_back(NewNode);

	NewNode = new Node();
	NewNode->SetPosition(ImVec2(-300.0f, -250.0f));
	NewNode->SetSize(ImVec2(150.0f, 80.0f));
	NodeArea->AddNode(NewNode);
	NodesOutsideComment.push_back(NewNode);

	// That node is fully inside the comment.
	NewNode = new Node();
	NewNode->SetPosition(ImVec2(10.0f, 10.0f));
	NewNode->SetSize(ImVec2(50.0f, 50.0f));
	NodeArea->AddNode(NewNode);
	NodesInsideComment.push_back(NewNode);

	NewNode = new Node();
	NewNode->SetPosition(ImVec2(150.0f, 150.0f));
	NewNode->SetSize(ImVec2(50.0f, 50.0f));
	NodeArea->AddNode(NewNode);
	NodesInsideComment.push_back(NewNode);

	// That node is partially inside the comment.
	NewNode = new Node();
	NewNode->SetPosition(ImVec2(150.0f, 150.0f));
	NewNode->SetSize(ImVec2(60.0f, 60.0f));
	NodeArea->AddNode(NewNode);
	NodesPartiallyInsideComment.push_back(NewNode);

	NewNode = new Node();
	NewNode->SetPosition(ImVec2(-150.0f, -150.0f));
	NewNode->SetSize(ImVec2(70.0f, 160.0f));
	NodeArea->AddNode(NewNode);
	NodesPartiallyInsideComment.push_back(NewNode);


	NodesInGroupComment = NodeArea->GetNodesInGroupComment(Comment);
	EXPECT_EQ(NodesInGroupComment.size(), NodesInsideComment.size());

	for (size_t i = 0; i < NodesOutsideComment.size(); i++)
	{
		for (size_t j = 0; j < NodesInGroupComment.size(); j++)
		{
			EXPECT_NE(NodesOutsideComment[i]->GetID(), NodesInGroupComment[j]->GetID());
		}
	}

	for (size_t i = 0; i < NodesInsideComment.size(); i++)
	{
		bool bFound = false;
		for (size_t j = 0; j < NodesInGroupComment.size(); j++)
		{
			if (NodesInsideComment[i]->GetID() == NodesInGroupComment[j]->GetID())
			{
				bFound = true;
				break;
			}
		}

		EXPECT_TRUE(bFound);
	}

	std::vector<ImVec2> NodesInsideCommentPositionsBeforeMove;
	for (size_t i = 0; i < NodesInsideComment.size(); i++)
	{
		NodesInsideCommentPositionsBeforeMove.push_back(NodesInsideComment[i]->GetPosition());
	}

	std::vector<ImVec2> NodesPartiallyInsideCommentPositionsBeforeMove;
	for (size_t i = 0; i < NodesPartiallyInsideComment.size(); i++)
	{
		NodesPartiallyInsideCommentPositionsBeforeMove.push_back(NodesPartiallyInsideComment[i]->GetPosition());
	}

	std::vector<ImVec2> NodesOutsideCommentPositionsBeforeMove;
	for (size_t i = 0; i < NodesOutsideComment.size(); i++)
	{
		NodesOutsideCommentPositionsBeforeMove.push_back(NodesOutsideComment[i]->GetPosition());
	}

	// Move comment.
	ImVec2 PositionShift = ImVec2(100.0f, 100.0f);
	Comment->SetPosition(Comment->GetPosition() + PositionShift);

	for (size_t i = 0; i < NodesInsideComment.size(); i++)
	{
		EXPECT_EQ(NodesInsideComment[i]->GetPosition(), NodesInsideCommentPositionsBeforeMove[i] + PositionShift);
		NodesInsideCommentPositionsBeforeMove[i] = NodesInsideComment[i]->GetPosition();
	}

	for (size_t i = 0; i < NodesPartiallyInsideComment.size(); i++)
	{
		EXPECT_EQ(NodesPartiallyInsideComment[i]->GetPosition(), NodesPartiallyInsideCommentPositionsBeforeMove[i]);
	}

	for (size_t i = 0; i < NodesOutsideComment.size(); i++)
	{
		EXPECT_EQ(NodesOutsideComment[i]->GetPosition(), NodesOutsideCommentPositionsBeforeMove[i]);
	}

	// Disable move elements with comment.
	Comment->SetMoveElementsWithComment(false);

	// Move comment again.
	PositionShift = ImVec2(200.0f, 200.0f);
	Comment->SetPosition(Comment->GetPosition() + PositionShift);

	for (size_t i = 0; i < NodesInsideComment.size(); i++)
	{
		EXPECT_EQ(NodesInsideComment[i]->GetPosition(), NodesInsideCommentPositionsBeforeMove[i]);
	}

	for (size_t i = 0; i < NodesPartiallyInsideComment.size(); i++)
	{
		EXPECT_EQ(NodesPartiallyInsideComment[i]->GetPosition(), NodesPartiallyInsideCommentPositionsBeforeMove[i]);
	}

	for (size_t i = 0; i < NodesOutsideComment.size(); i++)
	{
		EXPECT_EQ(NodesOutsideComment[i]->GetPosition(), NodesOutsideCommentPositionsBeforeMove[i]);
	}

	NODE_SYSTEM.Clear();
}

TEST(GroupComment, SetCaption_RejectsStringLongerThanMaxLength)
{
	NODE_SYSTEM.Clear();

	// Build a string that is exactly one character over the limit.
	const std::string OversizedCaption(GROUP_COMMENT_CAPTION_MAX_LENGTH + 1, 'X');

	GroupComment* NewGroupComment = new GroupComment();
	NewGroupComment->SetCaption(OversizedCaption);
	EXPECT_LE(NewGroupComment->GetCaption().size(), static_cast<size_t>(GROUP_COMMENT_CAPTION_MAX_LENGTH));

	delete NewGroupComment;
}

TEST(GroupComment, SetCaption_LeavesRoomForNullTerminator)
{
	NODE_SYSTEM.Clear();

	GroupComment* NewGroupComment = new GroupComment();

	// A caption of exactly the buffer size must be truncated by one character.
	NewGroupComment->SetCaption(std::string(GROUP_COMMENT_CAPTION_MAX_LENGTH, 'X'));
	EXPECT_EQ(NewGroupComment->GetCaption().size(), static_cast<size_t>(GROUP_COMMENT_CAPTION_MAX_LENGTH - 1));

	// A much longer caption is clamped the same way.
	NewGroupComment->SetCaption(std::string(GROUP_COMMENT_CAPTION_MAX_LENGTH * 2, 'X'));
	EXPECT_EQ(NewGroupComment->GetCaption().size(), static_cast<size_t>(GROUP_COMMENT_CAPTION_MAX_LENGTH - 1));

	// A caption that fits together with the null terminator is preserved unchanged.
	const std::string MaxFittingCaption(GROUP_COMMENT_CAPTION_MAX_LENGTH - 1, 'X');
	NewGroupComment->SetCaption(MaxFittingCaption);
	EXPECT_EQ(NewGroupComment->GetCaption(), MaxFittingCaption);

	delete NewGroupComment;
}

TEST(GroupComment, FromJson_EmptyObject_Returns_False)
{
	NODE_SYSTEM.Clear();

	GroupComment* Comment = new GroupComment();

	Json::Value EmptyJson(Json::objectValue);
	EXPECT_FALSE(Comment->FromJson(EmptyJson));

	delete Comment;
}

TEST(GroupComment, FromJson_MissingPositionField_Returns_False)
{
	NODE_SYSTEM.Clear();

	GroupComment* Comment = new GroupComment();

	Json::Value PartialJson(Json::objectValue);
	PartialJson["ID"] = "some_id";
	EXPECT_FALSE(Comment->FromJson(PartialJson));

	delete Comment;
}

TEST(GroupComment, FromJson_PositionFieldWrongType_Returns_False)
{
	NODE_SYSTEM.Clear();

	GroupComment* Comment = new GroupComment();

	Json::Value JsonWithBadPosition(Json::objectValue);
	JsonWithBadPosition["ID"] = "some_id";
	JsonWithBadPosition["Position"] = "not_an_object";
	EXPECT_FALSE(Comment->FromJson(JsonWithBadPosition));

	delete Comment;
}

TEST(NodeAreaGroupComment, GetNodesInGroupComment_ForeignGroupComment_ReturnsEmpty)
{
	NODE_SYSTEM.Clear();

	NodeArea* HostingArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(HostingArea, nullptr);

	NodeArea* QueriedArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(QueriedArea, nullptr);

	GroupComment* HostedComment = new GroupComment();
	HostedComment->SetPosition(ImVec2(0.0f, 0.0f));
	HostedComment->SetSize(ImVec2(200.0f, 200.0f));
	ASSERT_TRUE(HostingArea->AddGroupComment(HostedComment));

	// QueriedArea has a node whose bounding box sits inside HostedComment's rectangle.
	Node* NodeInQueriedArea = new Node();
	NodeInQueriedArea->SetPosition(ImVec2(50.0f, 50.0f));
	NodeInQueriedArea->SetSize(ImVec2(50.0f, 50.0f));
	ASSERT_TRUE(QueriedArea->AddNode(NodeInQueriedArea));

	std::vector<Node*> Result = QueriedArea->GetNodesInGroupComment(HostedComment);
	EXPECT_EQ(Result.size(), 0);

	NODE_SYSTEM.Clear();
}

TEST(GroupComment, MoveGroupComment_AfterAttachedNodeDeleted_DropsStaleAndMovesSurvivor)
{
	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);

	GroupComment* Comment = new GroupComment();
	Comment->SetSize(ImVec2(500, 500));
	ASSERT_TRUE(LocalNodeArea->AddGroupComment(Comment));

	// Two nodes fully inside the comment's rectangle.
	Node* DoomedNode = new Node();
	DoomedNode->SetPosition(ImVec2(50, 50));
	DoomedNode->SetSize(ImVec2(50, 50));
	ASSERT_TRUE(LocalNodeArea->AddNode(DoomedNode));

	Node* SurvivorNode = new Node();
	SurvivorNode->SetPosition(ImVec2(200, 200));
	SurvivorNode->SetSize(ImVec2(50, 50));
	ASSERT_TRUE(LocalNodeArea->AddNode(SurvivorNode));

	// Drag start: selecting the comment snapshots the IDs of the elements inside it.
	ASSERT_TRUE(LocalNodeArea->AddSelected(Comment));
	ASSERT_EQ(LocalNodeArea->GetGroupCommentAttachedNodeCount(Comment), 2);

	// An attached node is deleted before the move, leaving a stale cached ID.
	ASSERT_TRUE(LocalNodeArea->Delete(DoomedNode));

	// The move resolves each cached ID, drops the stale one, and moves the survivor.
	const ImVec2 SurvivorBefore = SurvivorNode->GetPosition();
	LocalNodeArea->MoveGroupComment(Comment, ImVec2(10, 10));
	EXPECT_EQ(LocalNodeArea->GetGroupCommentAttachedNodeCount(Comment), 1);
	EXPECT_EQ(SurvivorNode->GetPosition(), SurvivorBefore + ImVec2(10, 10));

	NODE_SYSTEM.Clear();
}

TEST(GroupComment, UnSelectAll_ClearsAttachedElements)
{
	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);

	GroupComment* Comment = new GroupComment();
	Comment->SetSize(ImVec2(500, 500));
	ASSERT_TRUE(LocalNodeArea->AddGroupComment(Comment));

	Node* NodeInside = new Node();
	NodeInside->SetPosition(ImVec2(50, 50));
	NodeInside->SetSize(ImVec2(50, 50));
	ASSERT_TRUE(LocalNodeArea->AddNode(NodeInside));

	ASSERT_TRUE(LocalNodeArea->AddSelected(Comment));
	ASSERT_EQ(LocalNodeArea->GetGroupCommentAttachedNodeCount(Comment), 1);

	// Deselecting all must drop the attached elements, as UnSelect(GroupComment*) does.
	LocalNodeArea->UnSelectAll();
	ASSERT_FALSE(LocalNodeArea->IsSelected(Comment));
	EXPECT_EQ(LocalNodeArea->GetGroupCommentAttachedNodeCount(Comment), 0);

	// The node leaves the comment, a later move of the comment must not take it along.
	NodeInside->SetPosition(ImVec2(1000, 1000));
	const ImVec2 CommentBefore = Comment->GetPosition();
	LocalNodeArea->MoveGroupComment(Comment, ImVec2(10, 10));
	EXPECT_EQ(Comment->GetPosition(), CommentBefore + ImVec2(10, 10));
	EXPECT_EQ(NodeInside->GetPosition(), ImVec2(1000, 1000));

	NODE_SYSTEM.Clear();
}

TEST(GroupComment, SetPosition_SelectedNodeInside_MovesWithComment)
{
	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);

	GroupComment* Comment = new GroupComment();
	Comment->SetSize(ImVec2(500, 500));
	ASSERT_TRUE(LocalNodeArea->AddGroupComment(Comment));

	Node* SelectedNode = new Node();
	SelectedNode->SetPosition(ImVec2(50, 50));
	SelectedNode->SetSize(ImVec2(50, 50));
	ASSERT_TRUE(LocalNodeArea->AddNode(SelectedNode));

	Node* UnselectedNode = new Node();
	UnselectedNode->SetPosition(ImVec2(200, 200));
	UnselectedNode->SetSize(ImVec2(50, 50));
	ASSERT_TRUE(LocalNodeArea->AddNode(UnselectedNode));

	ASSERT_EQ(LocalNodeArea->GetNodesInGroupComment(Comment).size(), 2);
	ASSERT_TRUE(LocalNodeArea->AddSelected(SelectedNode));

	// A move from code moves every element inside the comment, also a selected one.
	const ImVec2 Delta = ImVec2(100, 100);
	Comment->SetPosition(Comment->GetPosition() + Delta);

	EXPECT_EQ(UnselectedNode->GetPosition(), ImVec2(300, 300));
	EXPECT_EQ(SelectedNode->GetPosition(), ImVec2(150, 150));
	EXPECT_EQ(LocalNodeArea->GetNodesInGroupComment(Comment).size(), 2);

	NODE_SYSTEM.Clear();
}

TEST(GroupComment, SetPosition_SelectedRerouteNodeAndNestedCommentInside_MoveWithComment)
{
	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);

	GroupComment* OuterComment = new GroupComment();
	OuterComment->SetSize(ImVec2(500, 500));
	ASSERT_TRUE(LocalNodeArea->AddGroupComment(OuterComment));

	GroupComment* InnerComment = new GroupComment();
	InnerComment->SetPosition(ImVec2(300, 300));
	InnerComment->SetSize(ImVec2(100, 100));
	ASSERT_TRUE(LocalNodeArea->AddGroupComment(InnerComment));

	Node* OutNode = new Node();
	OutNode->AddSocket(new NodeSocket(OutNode, "TYPE_A", "out", NodeSocket::SocketFlow::Output));
	OutNode->SetPosition(ImVec2(20, 20));
	OutNode->SetSize(ImVec2(50, 50));
	ASSERT_TRUE(LocalNodeArea->AddNode(OutNode));

	Node* InNode = new Node();
	InNode->AddSocket(new NodeSocket(InNode, "TYPE_A", "in", NodeSocket::SocketFlow::Input));
	InNode->SetPosition(ImVec2(200, 20));
	InNode->SetSize(ImVec2(50, 50));
	ASSERT_TRUE(LocalNodeArea->AddNode(InNode));

	ASSERT_TRUE(LocalNodeArea->TryToConnect(OutNode, 0, InNode, 0));
	RerouteNode* Reroute = LocalNodeArea->AddRerouteNodeToConnection(OutNode, 0, InNode, 0, 0, ImVec2(120, 120));
	ASSERT_NE(Reroute, nullptr);

	ASSERT_EQ(LocalNodeArea->GetRerouteNodesInGroupComment(OuterComment).size(), 1);
	ASSERT_EQ(LocalNodeArea->GetGroupCommentsInGroupComment(OuterComment).size(), 1);
	ASSERT_TRUE(LocalNodeArea->AddSelected(Reroute));
	ASSERT_TRUE(LocalNodeArea->AddSelected(InnerComment));

	const ImVec2 Delta = ImVec2(1000, 1000);
	OuterComment->SetPosition(OuterComment->GetPosition() + Delta);

	EXPECT_EQ(OutNode->GetPosition(), ImVec2(1020, 1020));
	// RerouteNode has no public position getter, it has to be still inside the moved comment.
	EXPECT_EQ(LocalNodeArea->GetRerouteNodesInGroupComment(OuterComment).size(), 1);
	EXPECT_EQ(InnerComment->GetPosition(), ImVec2(1300, 1300));

	NODE_SYSTEM.Clear();
}

TEST(GroupComment, MoveGroupComment_NullGroupComment_IsIgnored)
{
	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);

	// Must not crash.
	LocalNodeArea->MoveGroupComment(nullptr, ImVec2(10, 10));

	NODE_SYSTEM.Clear();
}

TEST(GroupComment, MoveGroupComment_NestedGroupComment_MovesSharedNodeOnce)
{
	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);

	GroupComment* OuterComment = new GroupComment();
	OuterComment->SetPosition(ImVec2(0.0f, 0.0f));
	OuterComment->SetSize(ImVec2(500.0f, 500.0f));
	ASSERT_TRUE(LocalNodeArea->AddGroupComment(OuterComment));

	GroupComment* InnerComment = new GroupComment();
	InnerComment->SetPosition(ImVec2(50.0f, 50.0f));
	InnerComment->SetSize(ImVec2(300.0f, 300.0f));
	ASSERT_TRUE(LocalNodeArea->AddGroupComment(InnerComment));

	// The node is inside the inner comment, and therefore also inside the outer one.
	Node* SharedNode = new Node();
	SharedNode->SetPosition(ImVec2(100.0f, 100.0f));
	SharedNode->SetSize(ImVec2(50.0f, 50.0f));
	ASSERT_TRUE(LocalNodeArea->AddNode(SharedNode));

	const ImVec2 OuterBefore = OuterComment->GetPosition();
	const ImVec2 NodeBefore = SharedNode->GetPosition();
	const ImVec2 InnerBefore = InnerComment->GetPosition();
	const ImVec2 Delta = ImVec2(10.0f, 20.0f);

	OuterComment->SetPosition(OuterComment->GetPosition() + Delta);

	// Each element moves exactly once.
	EXPECT_EQ(OuterComment->GetPosition(), OuterBefore + Delta);
	EXPECT_EQ(InnerComment->GetPosition(), InnerBefore + Delta);
	EXPECT_EQ(SharedNode->GetPosition(), NodeBefore + Delta);

	// A second move accumulates correctly, the inner comment's fresh snapshot must not double-move either.
	OuterComment->SetPosition(OuterComment->GetPosition() + Delta);
	EXPECT_EQ(OuterComment->GetPosition(), OuterBefore + Delta + Delta);
	EXPECT_EQ(InnerComment->GetPosition(), InnerBefore + Delta + Delta);
	EXPECT_EQ(SharedNode->GetPosition(), NodeBefore + Delta + Delta);

	NODE_SYSTEM.Clear();
}

TEST(GroupComment, MoveGroupComment_IdenticalRectComments_ZeroDeltaMove_Terminates)
{
	NODE_SYSTEM.Clear();

	NodeArea* LocalNodeArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(LocalNodeArea, nullptr);

	GroupComment* FirstComment = new GroupComment();
	FirstComment->SetPosition(ImVec2(0.0f, 0.0f));
	FirstComment->SetSize(ImVec2(200.0f, 200.0f));
	ASSERT_TRUE(LocalNodeArea->AddGroupComment(FirstComment));

	GroupComment* SecondComment = new GroupComment();
	SecondComment->SetPosition(ImVec2(0.0f, 0.0f));
	SecondComment->SetSize(ImVec2(200.0f, 200.0f));
	ASSERT_TRUE(LocalNodeArea->AddGroupComment(SecondComment));

	// Completing the call without exhausting the stack is the pass criterion.
	FirstComment->SetPosition(FirstComment->GetPosition());

	EXPECT_EQ(FirstComment->GetPosition(), ImVec2(0.0f, 0.0f));
	EXPECT_EQ(SecondComment->GetPosition(), ImVec2(0.0f, 0.0f));

	NODE_SYSTEM.Clear();
}

TEST(GroupComment, PasteFromText_NestedCommentsWithContents_MovesEveryElementOnce)
{
	NODE_SYSTEM.Clear();

	NodeArea* SourceArea = NODE_SYSTEM.CreateNodeArea();
	NodeArea* TargetArea = NODE_SYSTEM.CreateNodeArea();
	ASSERT_NE(SourceArea, nullptr);
	ASSERT_NE(TargetArea, nullptr);

	GroupComment* OuterComment = new GroupComment();
	OuterComment->SetCaption("Outer");
	OuterComment->SetSize(ImVec2(500.0f, 500.0f));
	ASSERT_TRUE(SourceArea->AddGroupComment(OuterComment));

	GroupComment* InnerComment = new GroupComment();
	InnerComment->SetCaption("Inner");
	InnerComment->SetPosition(ImVec2(300.0f, 300.0f));
	InnerComment->SetSize(ImVec2(150.0f, 150.0f));
	ASSERT_TRUE(SourceArea->AddGroupComment(InnerComment));

	Node* NodeInOuter = new Node();
	NodeInOuter->SetName("InOuter");
	NodeInOuter->SetPosition(ImVec2(50.0f, 50.0f));
	NodeInOuter->SetSize(ImVec2(50.0f, 50.0f));
	NodeInOuter->AddSocket(new NodeSocket(NodeInOuter, "TYPE_A", "Out", NodeSocket::SocketFlow::Output));
	ASSERT_TRUE(SourceArea->AddNode(NodeInOuter));

	Node* NodeInInner = new Node();
	NodeInInner->SetName("InInner");
	NodeInInner->SetPosition(ImVec2(320.0f, 320.0f));
	NodeInInner->SetSize(ImVec2(50.0f, 50.0f));
	NodeInInner->AddSocket(new NodeSocket(NodeInInner, "TYPE_A", "In", NodeSocket::SocketFlow::Input));
	ASSERT_TRUE(SourceArea->AddNode(NodeInInner));

	ASSERT_TRUE(SourceArea->TryToConnect(NodeInOuter, 0, NodeInInner, 0));
	ASSERT_NE(SourceArea->AddRerouteNodeToConnection(NodeInOuter, 0, NodeInInner, 0, 0, ImVec2(400.0f, 400.0f)), nullptr);

	ASSERT_EQ(SourceArea->GetGroupCommentsInGroupComment(OuterComment).size(), 1);
	ASSERT_EQ(SourceArea->GetNodesInGroupComment(OuterComment).size(), 2);
	ASSERT_EQ(SourceArea->GetNodesInGroupComment(InnerComment).size(), 1);
	ASSERT_EQ(SourceArea->GetRerouteNodesInGroupComment(InnerComment).size(), 1);

	ASSERT_TRUE(SourceArea->AddSelected(OuterComment));
	ASSERT_TRUE(SourceArea->AddSelected(InnerComment));
	ASSERT_TRUE(SourceArea->AddSelected(NodeInOuter));
	ASSERT_TRUE(SourceArea->AddSelected(NodeInInner));

	ASSERT_TRUE(TargetArea->PasteFromText(SourceArea->CopySelectedToText()));
	ASSERT_EQ(TargetArea->GetGroupCommentsByName("Outer").size(), 1);
	ASSERT_EQ(TargetArea->GetGroupCommentsByName("Inner").size(), 1);
	ASSERT_EQ(TargetArea->GetNodesByName("InOuter").size(), 1);
	ASSERT_EQ(TargetArea->GetNodesByName("InInner").size(), 1);

	GroupComment* PastedOuterComment = TargetArea->GetGroupCommentsByName("Outer")[0];
	GroupComment* PastedInnerComment = TargetArea->GetGroupCommentsByName("Inner")[0];
	Node* PastedNodeInOuter = TargetArea->GetNodesByName("InOuter")[0];
	Node* PastedNodeInInner = TargetArea->GetNodesByName("InInner")[0];

	const ImVec2 Shift = PastedOuterComment->GetPosition() - OuterComment->GetPosition();
	ASSERT_NE(Shift, ImVec2(0.0f, 0.0f));

	// Every pasted element has to be moved by the same shift, nested elements included.
	EXPECT_EQ(PastedInnerComment->GetPosition() - InnerComment->GetPosition(), Shift);
	EXPECT_EQ(PastedNodeInOuter->GetPosition() - NodeInOuter->GetPosition(), Shift);
	EXPECT_EQ(PastedNodeInInner->GetPosition() - NodeInInner->GetPosition(), Shift);

	const std::vector<std::pair<ImVec2, ImVec2>> OriginalSegments = SourceArea->GetConnectionSegments(NodeInOuter, 0, NodeInInner, 0);
	const std::vector<std::pair<ImVec2, ImVec2>> PastedSegments = TargetArea->GetConnectionSegments(PastedNodeInOuter, 0, PastedNodeInInner, 0);
	ASSERT_EQ(OriginalSegments.size(), 2);
	ASSERT_EQ(PastedSegments.size(), 2);
	EXPECT_EQ(PastedSegments[0].second - OriginalSegments[0].second, Shift);

	EXPECT_EQ(TargetArea->GetGroupCommentsInGroupComment(PastedOuterComment).size(), 1);
	EXPECT_EQ(TargetArea->GetNodesInGroupComment(PastedOuterComment).size(), 2);
	EXPECT_EQ(TargetArea->GetNodesInGroupComment(PastedInnerComment).size(), 1);
	EXPECT_EQ(TargetArea->GetRerouteNodesInGroupComment(PastedInnerComment).size(), 1);

	NODE_SYSTEM.Clear();
}