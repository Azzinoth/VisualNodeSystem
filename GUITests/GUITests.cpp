#include "GUITests.h"
using namespace VisNodeSys;

#include <cstdlib>
#include <cstring>
#include <memory>
#include <set>

namespace
{
	// Records the font that is current while the area draws the node.
	class FontRecordingNode : public Node
	{
	public:
		ImFont* FontInDraw = nullptr;

		void Draw() override
		{
			Node::Draw();
			FontInDraw = ImGui::GetFont();
		}
	};

	// A new area with a FontRecordingNode is drawn for two frames in the current ImGui context.
	FontRecordingNode* DrawAreaWithFontRecordingNode(HeadlessGUISession& Session)
	{
		NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
		Area->SetIsFillingWindow(true);

		FontRecordingNode* RecordingNode = new FontRecordingNode();
		RecordingNode->AddSocket(new NodeSocket(RecordingNode, "T", "in", NodeSocket::SocketFlow::Input));
		Area->AddNode(RecordingNode);

		Session.RunFrame([&]() { Area->Update(); });
		Session.RunFrame([&]() { Area->Update(); });
		return RecordingNode;
	}

	// The font is compared with the fonts of the current atlas before its name is read, a font of another context may be freed.
	bool IsLibraryFontOfCurrentContext(const ImFont* Font)
	{
		const ImFontAtlas* Atlas = ImGui::GetIO().Fonts;
		for (int i = 0; i < Atlas->Fonts.Size; i++)
		{
			if (Atlas->Fonts[i] == Font)
				return std::strcmp(Font->GetDebugName(), "VisualNodeSystem") == 0;
		}

		return false;
	}

	std::set<void*> BlocksOfTrackingAllocator;
	int ForeignBlocksFreed = 0;

	void* TrackingAllocate(const size_t Size, void*)
	{
		void* Block = std::malloc(Size);
		BlocksOfTrackingAllocator.insert(Block);
		return Block;
	}

	void TrackingFree(void* Block, void*)
	{
		if (Block == nullptr)
			return;

		// A real custom allocator would corrupt its heap with a block it did not allocate.
		if (BlocksOfTrackingAllocator.erase(Block) == 0)
		{
			ForeignBlocksFreed++;
			return;
		}

		std::free(Block);
	}

	// A node with its own context menu, as the library expects one: OpenContextMenu returns true and Draw opens and draws the popup.
	class OwnContextMenuNode : public Node
	{
	public:
		int OpenContextMenuCalls = 0;
		bool bMenuShownInLastDraw = false;

	protected:
		bool bOpenMenu = false;

		bool OpenContextMenu() override
		{
			OpenContextMenuCalls++;
			bOpenMenu = true;
			return true;
		}

		void Draw() override
		{
			Node::Draw();
			if (bOpenMenu)
			{
				bOpenMenu = false;
				ImGui::OpenPopup("##own_context_menu");
			}

			bMenuShownInLastDraw = false;
			if (ImGui::BeginPopup("##own_context_menu"))
			{
				bMenuShownInLastDraw = true;
				ImGui::MenuItem("Node action");
				ImGui::EndPopup();
			}
		}
	};

	// A node with a value field, as LoopNode has.
	class ValueFieldNode : public Node
	{
	public:
		float Value = 0.0f;
		ImVec2 FieldMin;
		ImVec2 FieldMax;

	protected:
		void Draw() override
		{
			Node::Draw();
			ImGui::SetCursorScreenPos(ImGui::GetCursorScreenPos() + ImVec2(20.0f, 40.0f));
			ImGui::SetNextItemWidth(50.0f);
			ImGui::DragFloat("##value", &Value);
			FieldMin = ImGui::GetItemRectMin();
			FieldMax = ImGui::GetItemRectMax();
		}
	};

	Node* AddNodeWithSockets(NodeArea* Area, const ImVec2 Position, const bool bWithInput, const bool bWithOutput)
	{
		Node* NewNode = new Node();
		if (bWithInput)
			NewNode->AddSocket(new NodeSocket(NewNode, "T", "in", NodeSocket::SocketFlow::Input));
		if (bWithOutput)
			NewNode->AddSocket(new NodeSocket(NewNode, "T", "out", NodeSocket::SocketFlow::Output));
		NewNode->SetPosition(Position);
		Area->AddNode(NewNode);
		return NewNode;
	}

	ImVec2 GetSocketPosition(NodeArea* Area, Node* Node, const NodeSocket::SocketFlow Flow)
	{
		return Area->SocketToPosition(Node, Node->GetSocketIDByIndex(0, Flow));
	}

	// The host window starts at (0, 0), so the area starts 300 pixels from the left edge of the display, as beside a side panel.
	const ImVec2 AreaBesidePanelPosition = ImVec2(300.0f, 0.0f);

	NodeArea* CreateAreaBesidePanel()
	{
		NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
		Area->SetPosition(AreaBesidePanelPosition);
		Area->SetSize(ImVec2(900.0f, 700.0f));
		return Area;
	}

	// Reroute nodes are read from the saved area, the public functions return them only converted to screen coordinates.
	ImVec2 GetFirstRerouteNodePosition(const NodeArea* Area)
	{
		const std::string Text = Area->ToJson();
		Json::Value Root;
		JSONCPP_STRING Error;
		Json::CharReaderBuilder Builder;
		const std::unique_ptr<Json::CharReader> Reader(Builder.newCharReader());
		if (!Reader->parse(Text.c_str(), Text.c_str() + Text.size(), &Root, &Error))
			return ImVec2(-1.0f, -1.0f);

		const Json::Value& Reroute = Root["Connections"]["0"]["RerouteConnections"]["0"];
		return ImVec2(Reroute["PositionX"].asFloat(), Reroute["PositionY"].asFloat());
	}
}

TEST(GUITests, Initialize_BeforeImGuiContext_AreaIsDrawnWithLibraryFont)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	NODE_SYSTEM.Initialize(false);
	Session.CreateContext();

	const FontRecordingNode* RecordingNode = DrawAreaWithFontRecordingNode(Session);
	EXPECT_TRUE(IsLibraryFontOfCurrentContext(RecordingNode->FontInDraw));
}

TEST(GUITests, ImGuiContextRecreated_AreaIsDrawnWithFontOfNewContext)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	ImGuiContext* FirstContext = Session.CreateContext();
	NODE_SYSTEM.Initialize(false);
	DrawAreaWithFontRecordingNode(Session);

	NODE_SYSTEM.Clear();
	Session.DestroyContext(FirstContext);
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	const FontRecordingNode* RecordingNode = DrawAreaWithFontRecordingNode(Session);
	EXPECT_TRUE(IsLibraryFontOfCurrentContext(RecordingNode->FontInDraw));
}

TEST(GUITests, SecondImGuiContext_AreaIsDrawnWithFontOfItsOwnContext)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);
	DrawAreaWithFontRecordingNode(Session);

	// The first context stays alive, as in an application with one ImGui context per window.
	Session.CreateContext();
	const FontRecordingNode* RecordingNode = DrawAreaWithFontRecordingNode(Session);
	EXPECT_TRUE(IsLibraryFontOfCurrentContext(RecordingNode->FontInDraw));
}

TEST(GUITests, LegacyBackend_ContextCreatedAfterInitialize_AreaIsDrawnWithCurrentFont)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	NODE_SYSTEM.Initialize(false);
	// The font atlas is locked during a frame, so the library font can not be added there.
	Session.CreateContext(false);

	const FontRecordingNode* RecordingNode = DrawAreaWithFontRecordingNode(Session);
	EXPECT_EQ(ImGui::GetIO().Fonts->Fonts.Size, 1);
	EXPECT_EQ(RecordingNode->FontInDraw, ImGui::GetIO().Fonts->Fonts[0]);
}

TEST(GUITests, CustomImGuiAllocator_EveryBlockFreedByImGuiCameFromIt)
{
	NODE_SYSTEM.Clear();
	BlocksOfTrackingAllocator.clear();
	ForeignBlocksFreed = 0;

	ImGuiMemAllocFunc PreviousAllocate = nullptr;
	ImGuiMemFreeFunc PreviousFree = nullptr;
	void* PreviousUserData = nullptr;
	ImGui::GetAllocatorFunctions(&PreviousAllocate, &PreviousFree, &PreviousUserData);
	ImGui::SetAllocatorFunctions(TrackingAllocate, TrackingFree, nullptr);

	{
		HeadlessGUISession Session;
		ImGuiContext* Context = Session.CreateContext();
		NODE_SYSTEM.Initialize(false);
		Session.DestroyContext(Context);
	}

	ImGui::SetAllocatorFunctions(PreviousAllocate, PreviousFree, PreviousUserData);
	EXPECT_EQ(ForeignBlocksFreed, 0);
}

TEST(GUITests, TwoAreasInOneWindow_EachAreaTakesItsOwnClicksAndContextMenu)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* LeftArea = NODE_SYSTEM.CreateNodeArea();
	LeftArea->SetPosition(ImVec2(0.0f, 0.0f));
	LeftArea->SetSize(ImVec2(600.0f, 700.0f));
	NodeArea* RightArea = NODE_SYSTEM.CreateNodeArea();
	RightArea->SetPosition(ImVec2(640.0f, 0.0f));
	RightArea->SetSize(ImVec2(600.0f, 700.0f));

	Node* LeftNode = new Node();
	LeftNode->SetSize(ImVec2(150.0f, 80.0f));
	LeftNode->SetPosition(ImVec2(100.0f, 100.0f));
	ASSERT_TRUE(LeftArea->AddNode(LeftNode));
	Node* RightNode = new Node();
	RightNode->SetSize(ImVec2(150.0f, 80.0f));
	RightNode->SetPosition(ImVec2(100.0f, 100.0f));
	ASSERT_TRUE(RightArea->AddNode(RightNode));

	// The host does not push an ImGui ID of its own for each area.
	auto DrawAreas = [&]() {
		LeftArea->Update();
		RightArea->Update();
	};
	Session.RunFrame(DrawAreas);
	Session.RunFrame(DrawAreas);

	// A node is at local (100, 100), so its body is around (175, 150) from the origin of its area.
	Session.Click(ImVec2(300.0f, 500.0f), 0, DrawAreas);
	EXPECT_TRUE(LeftArea->IsFocused());
	EXPECT_FALSE(RightArea->IsFocused());
	Session.Click(ImVec2(175.0f, 150.0f), 0, DrawAreas);
	EXPECT_TRUE(LeftArea->IsSelected(LeftNode));
	Session.Click(ImVec2(300.0f, 500.0f), 1, DrawAreas);
	ASSERT_EQ(ImGui::GetCurrentContext()->OpenPopupStack.Size, 1);
	const ImGuiID LeftContextMenuID = ImGui::GetCurrentContext()->OpenPopupStack[0].PopupId;
	// A click outside of the context menu closes it.
	Session.Click(ImVec2(500.0f, 650.0f), 0, DrawAreas);

	Session.Click(ImVec2(940.0f, 500.0f), 0, DrawAreas);
	EXPECT_TRUE(RightArea->IsFocused());
	EXPECT_FALSE(LeftArea->IsFocused());
	Session.Click(ImVec2(815.0f, 150.0f), 0, DrawAreas);
	EXPECT_TRUE(RightArea->IsSelected(RightNode));
	Session.Click(ImVec2(940.0f, 500.0f), 1, DrawAreas);
	ASSERT_EQ(ImGui::GetCurrentContext()->OpenPopupStack.Size, 1);
	EXPECT_NE(ImGui::GetCurrentContext()->OpenPopupStack[0].PopupId, LeftContextMenuID);
}

TEST(GUITests, GetRenderedViewCenter_AfterImGuiContextDestroyed_UsesLastRenderedSize)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	ImGuiContext* Context = Session.CreateContext();
	NODE_SYSTEM.Initialize(false);
	NodeArea* Area = DrawAreaWithFontRecordingNode(Session)->GetParentArea();
	const ImVec2 CenterWhileContextAlive = Area->GetRenderedViewCenter();

	// The host destroys the ImGui context and keeps the area.
	Session.DestroyContext(Context);
	EXPECT_EQ(Area->GetRenderedViewCenter().x, CenterWhileContextAlive.x);
	EXPECT_EQ(Area->GetRenderedViewCenter().y, CenterWhileContextAlive.y);
}

TEST(GUITests, CenterViewOnAllElements_AfterImGuiContextDestroyed_UsesLastRenderedSize)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	ImGuiContext* Context = Session.CreateContext();
	NODE_SYSTEM.Initialize(false);
	NodeArea* Area = DrawAreaWithFontRecordingNode(Session)->GetParentArea();
	ASSERT_TRUE(Area->CenterViewOnAllElements());
	const ImVec2 OffsetWhileContextAlive = Area->GetRenderOffset();
	Area->SetRenderOffset(ImVec2(0.0f, 0.0f));

	Session.DestroyContext(Context);
	EXPECT_TRUE(Area->CenterViewOnAllElements());
	EXPECT_EQ(Area->GetRenderOffset().x, OffsetWhileContextAlive.x);
	EXPECT_EQ(Area->GetRenderOffset().y, OffsetWhileContextAlive.y);
}

TEST(GUITests, RightClick_SelectedNodeWithOwnContextMenu_OpensOwnMenu)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	OwnContextMenuNode* MenuNode = new OwnContextMenuNode();
	MenuNode->SetPosition(ImVec2(100.0f, 100.0f));
	MenuNode->SetSize(ImVec2(200.0f, 150.0f));
	ASSERT_TRUE(Area->AddNode(MenuNode));
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	Session.Click(ImVec2(200.0f, 200.0f), 0, Draw);
	ASSERT_TRUE(Area->IsSelected(MenuNode));

	Session.Click(ImVec2(200.0f, 200.0f), 1, Draw);
	for (int i = 0; i < 3; i++)
		Session.RunFrame(Draw);

	EXPECT_EQ(MenuNode->OpenContextMenuCalls, 1);
	EXPECT_TRUE(MenuNode->bMenuShownInLastDraw);
	EXPECT_EQ(ImGui::GetCurrentContext()->OpenPopupStack.Size, 1);
}

TEST(GUITests, WireDrag_ReleasedOnOutputSocket_DoesNotConnect)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	Node* Source = AddNodeWithSockets(Area, ImVec2(100.0f, 100.0f), false, true);
	Node* Target = AddNodeWithSockets(Area, ImVec2(500.0f, 100.0f), true, true);
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	const ImVec2 SourceOutput = GetSocketPosition(Area, Source, NodeSocket::SocketFlow::Output);
	Session.Drag(SourceOutput, GetSocketPosition(Area, Target, NodeSocket::SocketFlow::Output), Draw);
	EXPECT_EQ(Area->GetConnectionCount(), 0);

	// The same drag released on the input socket connects, so the drag itself reaches the area.
	Session.Drag(SourceOutput, GetSocketPosition(Area, Target, NodeSocket::SocketFlow::Input), Draw);
	EXPECT_EQ(Area->GetConnectionCount(), 1);
}

TEST(GUITests, WireDrag_SourceNodeDeletedWhileButtonIsHeld_ReleaseDoesNotConnect)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	Node* Source = AddNodeWithSockets(Area, ImVec2(100.0f, 100.0f), false, true);
	Node* Target = AddNodeWithSockets(Area, ImVec2(500.0f, 100.0f), true, false);
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	const ImVec2 SourceOutput = GetSocketPosition(Area, Source, NodeSocket::SocketFlow::Output);
	const ImVec2 TargetInput = GetSocketPosition(Area, Target, NodeSocket::SocketFlow::Input);
	Session.MoveMouse(SourceOutput, Draw);
	Session.SetMouseButton(0, true, Draw);
	Session.MoveMouse((SourceOutput + TargetInput) * 0.5f, Draw);

	// As the Delete key or a callback would do while the wire is dragged.
	ASSERT_TRUE(Area->Delete(Source));
	Session.MoveMouse(TargetInput, Draw);
	Session.SetMouseButton(0, false, Draw);
	Session.RunFrame(Draw);

	EXPECT_EQ(Area->GetNodeCount(), 1);
	EXPECT_EQ(Area->GetConnectionCount(), 0);
}

TEST(GUITests, HoveredSocket_ItsNodeDeleted_IsNoLongerReported)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	Node* Target = AddNodeWithSockets(Area, ImVec2(500.0f, 100.0f), true, false);
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	Session.MoveMouse(GetSocketPosition(Area, Target, NodeSocket::SocketFlow::Input), Draw);
	ASSERT_EQ(Area->GetHoveredSocket(), Target->GetSocketByIndex(0, NodeSocket::SocketFlow::Input));

	ASSERT_TRUE(Area->Delete(Target));
	EXPECT_EQ(Area->GetHoveredSocket(), nullptr);
	Session.RunFrame(Draw);
	EXPECT_EQ(Area->GetHoveredSocket(), nullptr);
}

TEST(GUITests, OverlappingNodes_MouseInOverlap_NodeDrawnOnTopIsHoveredSelectedAndDragged)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	// Nodes are drawn in the order they were added, so Top covers a part of Bottom.
	Node* Bottom = new Node();
	Bottom->SetPosition(ImVec2(100.0f, 100.0f));
	Bottom->SetSize(ImVec2(200.0f, 100.0f));
	ASSERT_TRUE(Area->AddNode(Bottom));
	Node* Top = new Node();
	Top->SetPosition(ImVec2(150.0f, 120.0f));
	Top->SetSize(ImVec2(200.0f, 100.0f));
	ASSERT_TRUE(Area->AddNode(Top));
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	const ImVec2 Overlap = ImVec2(250.0f, 170.0f);
	Session.MoveMouse(Overlap, Draw);
	EXPECT_EQ(Area->GetHovered(), Top);

	Session.Click(Overlap, 0, Draw);
	EXPECT_TRUE(Area->IsSelected(Top));
	EXPECT_FALSE(Area->IsSelected(Bottom));

	Session.Drag(Overlap, Overlap + ImVec2(100.0f, 0.0f), Draw);
	EXPECT_EQ(Top->GetPosition().x, 250.0f);
	EXPECT_EQ(Bottom->GetPosition().x, 100.0f);
}

TEST(GUITests, DragThatStartsInValueField_LeavesField_ChangesValueAndDoesNotMoveNode)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	ValueFieldNode* FieldNode = new ValueFieldNode();
	FieldNode->SetPosition(ImVec2(100.0f, 100.0f));
	FieldNode->SetSize(ImVec2(200.0f, 120.0f));
	ASSERT_TRUE(Area->AddNode(FieldNode));
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	// The field is 50 pixels wide, so the cursor leaves it during the drag.
	const ImVec2 InField = (FieldNode->FieldMin + FieldNode->FieldMax) * 0.5f;
	Session.Drag(InField, InField + ImVec2(100.0f, 0.0f), Draw);
	EXPECT_NE(FieldNode->Value, 0.0f);
	EXPECT_EQ(FieldNode->GetPosition().x, 100.0f);

	// A drag on the body of the node still moves it.
	const float PositionBeforeBodyDrag = FieldNode->GetPosition().x;
	const ImVec2 OnBody = FieldNode->FieldMax + ImVec2(20.0f, 20.0f);
	Session.Drag(OnBody, OnBody + ImVec2(50.0f, 0.0f), Draw);
	EXPECT_EQ(FieldNode->GetPosition().x, PositionBeforeBodyDrag + 50.0f);
}

TEST(GUITests, AreaWithPosition_GroupComment_IsHoveredAndSelectedWhereItIsDrawn)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = CreateAreaBesidePanel();
	GroupComment* Comment = new GroupComment();
	Comment->SetPosition(ImVec2(100.0f, 100.0f));
	Comment->SetSize(ImVec2(300.0f, 200.0f));
	ASSERT_TRUE(Area->AddGroupComment(Comment));
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1100.0f, 650.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	// The comment is drawn from (400, 100) to (700, 300), 300 pixels to the left of it is empty grid.
	Session.MoveMouse(ImVec2(550.0f, 200.0f), Draw);
	EXPECT_EQ(Area->GetHoveredGroupComment(), Comment);
	Session.MoveMouse(ImVec2(350.0f, 200.0f), Draw);
	EXPECT_EQ(Area->GetHoveredGroupComment(), nullptr);

	Session.Click(ImVec2(350.0f, 125.0f), 0, Draw);
	EXPECT_FALSE(Area->IsSelected(Comment));
	Session.Click(ImVec2(550.0f, 125.0f), 0, Draw);
	EXPECT_TRUE(Area->IsSelected(Comment));
}

TEST(GUITests, AreaWithPosition_DoubleClickOnWire_AddsRerouteNodeUnderCursor)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = CreateAreaBesidePanel();
	Node* Source = AddNodeWithSockets(Area, ImVec2(100.0f, 100.0f), false, true);
	Node* Target = AddNodeWithSockets(Area, ImVec2(500.0f, 100.0f), true, false);
	ASSERT_TRUE(Area->TryToConnect(Source, 0, Target, 0));
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1100.0f, 650.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	const ImVec2 OnWire = (GetSocketPosition(Area, Source, NodeSocket::SocketFlow::Output) + GetSocketPosition(Area, Target, NodeSocket::SocketFlow::Input)) * 0.5f;
	Session.Click(OnWire, 0, Draw);
	Session.Click(OnWire, 0, Draw);
	ASSERT_EQ(Area->GetRerouteConnectionCount(), 1);

	const ImVec2 ReroutePosition = GetFirstRerouteNodePosition(Area);
	EXPECT_FLOAT_EQ(ReroutePosition.x, OnWire.x - AreaBesidePanelPosition.x);
	EXPECT_FLOAT_EQ(ReroutePosition.y, OnWire.y - AreaBesidePanelPosition.y);
}

TEST(GUITests, AreaWithPosition_RightClick_RecordsClickInAreaCoordinates)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = CreateAreaBesidePanel();
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1100.0f, 650.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	// "Add Group Comment" and the node list of the menu place new elements at this position.
	Session.Click(ImVec2(800.0f, 500.0f), 1, Draw);
	const ImVec2 Recorded = Area->GetContextMenuOpenState().MousePositionRecorded;
	EXPECT_FLOAT_EQ(Recorded.x, 800.0f - AreaBesidePanelPosition.x);
	EXPECT_FLOAT_EQ(Recorded.y, 500.0f - AreaBesidePanelPosition.y);
}

TEST(GUITests, AreaWithPosition_MouseWheel_KeepsPointUnderCursor)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = CreateAreaBesidePanel();
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1100.0f, 650.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	const ImVec2 Cursor = ImVec2(800.0f, 400.0f);
	Session.MoveMouse(Cursor, Draw);
	const float ZoomBefore = Area->GetZoomFactor();
	const ImVec2 LocalBefore = (Cursor - AreaBesidePanelPosition - Area->GetRenderOffset()) / ZoomBefore;

	ImGui::GetIO().AddMouseWheelEvent(0.0f, 1.0f);
	Session.RunFrame(Draw);
	ASSERT_NE(Area->GetZoomFactor(), ZoomBefore);

	const ImVec2 LocalAfter = (Cursor - AreaBesidePanelPosition - Area->GetRenderOffset()) / Area->GetZoomFactor();
	EXPECT_NEAR(LocalAfter.x, LocalBefore.x, 0.01f);
	EXPECT_NEAR(LocalAfter.y, LocalBefore.y, 0.01f);
}

TEST(GUITests, CtrlXHeld_SelectionWithNodeThatCanNotBeDestroyed_CtrlVPastesCutNodesBack)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	Node* OrdinaryNode = AddNodeWithSockets(Area, ImVec2(100.0f, 100.0f), false, false);
	OrdinaryNode->SetName("Ordinary");
	// CustomNode may be copied, but not destroyed by the user.
	Node* NotDestroyableNode = new CustomNode();
	NotDestroyableNode->SetPosition(ImVec2(400.0f, 100.0f));
	ASSERT_TRUE(Area->AddNode(NotDestroyableNode));
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());
	ASSERT_TRUE(Area->AddSelected(OrdinaryNode));
	ASSERT_TRUE(Area->AddSelected(NotDestroyableNode));

	// A real key press lasts several frames.
	ImGuiIO& IO = ImGui::GetIO();
	IO.AddKeyEvent(ImGuiKey_LeftCtrl, true);
	Session.RunFrame(Draw);
	IO.AddKeyEvent(ImGuiKey_X, true);
	for (int i = 0; i < 3; i++)
		Session.RunFrame(Draw);
	IO.AddKeyEvent(ImGuiKey_X, false);
	Session.RunFrame(Draw);
	EXPECT_EQ(Area->GetNodeCount(), 1);
	EXPECT_EQ(Area->GetNodesByName("CustomNode").size(), 1);

	IO.AddKeyEvent(ImGuiKey_V, true);
	Session.RunFrame(Draw);
	IO.AddKeyEvent(ImGuiKey_V, false);
	IO.AddKeyEvent(ImGuiKey_LeftCtrl, false);
	Session.RunFrame(Draw);
	EXPECT_EQ(Area->GetNodesByName("Ordinary").size(), 1);
	EXPECT_EQ(Area->GetNodesByName("CustomNode").size(), 1);
}

TEST(GUITests, CommentResize_ReleasedOutsideArea_NextGridDragPansInsteadOfResizing)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	// The area covers (0, 0) - (600, 600) of the 1280 x 720 host window.
	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetSize(ImVec2(600.0f, 600.0f));
	GroupComment* Comment = new GroupComment();
	Comment->SetPosition(ImVec2(100.0f, 100.0f));
	Comment->SetSize(ImVec2(300.0f, 200.0f));
	ASSERT_TRUE(Area->AddGroupComment(Comment));
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(550.0f, 50.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	// The resize strip of the right edge spans x 389 to 396, below the caption.
	const ImVec2 RightEdge = ImVec2(392.5f, 270.0f);
	Session.MoveMouse(RightEdge, Draw);
	Session.SetMouseButton(0, true, Draw);
	Session.MoveMouse(RightEdge + ImVec2(20.0f, 0.0f), Draw);
	Session.MoveMouse(RightEdge + ImVec2(40.0f, 0.0f), Draw);
	ASSERT_EQ(Comment->GetSize().x, 340.0f);

	Session.MoveMouse(ImVec2(900.0f, 270.0f), Draw);
	Session.SetMouseButton(0, false, Draw);
	Session.RunFrame(Draw);

	const ImVec2 OffsetBefore = Area->GetRenderOffset();
	Session.Drag(ImVec2(560.0f, 60.0f), ImVec2(520.0f, 20.0f), Draw);
	EXPECT_EQ(Comment->GetSize().x, 340.0f);
	EXPECT_EQ(Area->GetRenderOffset().x - OffsetBefore.x, -40.0f);
	EXPECT_EQ(Area->GetRenderOffset().y - OffsetBefore.y, -40.0f);
}

TEST(GUITests, WireDrag_ReleasedOutsideArea_LaterClickOnInputSocketDoesNotConnect)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	// The area covers (0, 0) - (600, 600) of the 1280 x 720 host window.
	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetSize(ImVec2(600.0f, 600.0f));
	Node* Source = AddNodeWithSockets(Area, ImVec2(100.0f, 400.0f), false, true);
	Node* Target = AddNodeWithSockets(Area, ImVec2(350.0f, 400.0f), true, false);
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(550.0f, 50.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	const ImVec2 SourceOutput = GetSocketPosition(Area, Source, NodeSocket::SocketFlow::Output);
	Session.MoveMouse(SourceOutput, Draw);
	Session.SetMouseButton(0, true, Draw);
	Session.MoveMouse(SourceOutput + ImVec2(30.0f, 0.0f), Draw);
	Session.MoveMouse(ImVec2(900.0f, 450.0f), Draw);
	Session.SetMouseButton(0, false, Draw);
	Session.RunFrame(Draw);

	Session.Click(GetSocketPosition(Area, Target, NodeSocket::SocketFlow::Input), 0, Draw);
	EXPECT_EQ(Area->GetConnectionCount(), 0);
}