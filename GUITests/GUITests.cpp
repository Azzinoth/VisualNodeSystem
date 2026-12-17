#include "GUITests.h"
using namespace VisNodeSys;

#include <algorithm>
#include <cfloat>
#include <cmath>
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

	// A node with a read-only text field, as a node that shows a file path or a log would have.
	class ReadOnlyTextFieldNode : public Node
	{
	public:
		char Text[64] = "FieldText";
		ImVec2 FieldMin;
		ImVec2 FieldMax;

	protected:
		void Draw() override
		{
			Node::Draw();
			ImGui::SetCursorScreenPos(ImGui::GetCursorScreenPos() + ImVec2(20.0f, 40.0f));
			ImGui::SetNextItemWidth(120.0f);
			ImGui::InputText("##text", Text, sizeof(Text), ImGuiInputTextFlags_ReadOnly);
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

	// A host widget beside the area, a click on it takes the ImGui focus from the area. The area must leave x 1000 to 1200 free.
	const ImVec2 SidePanelButtonCenter = ImVec2(1100.0f, 120.0f);

	void DrawSidePanelButton()
	{
		ImGui::SetCursorScreenPos(ImVec2(1000.0f, 100.0f));
		ImGui::Button("Side panel button", ImVec2(200.0f, 40.0f));
	}

	void PressKey(HeadlessGUISession& Session, const ImGuiKey Key, const std::function<void()>& Draw)
	{
		ImGui::GetIO().AddKeyEvent(Key, true);
		Session.RunFrame(Draw);
		ImGui::GetIO().AddKeyEvent(Key, false);
		Session.RunFrame(Draw);
	}

	// The key for shortcuts and multi-selection as a backend sends it: Cmd (Super) on macOS, where ImGui turns it into Ctrl
	// (io.ConfigMacOSXBehaviors), and Ctrl elsewhere. ImGui widgets read the modifier, the area reads the key, a backend sends both.
	void SetShortcutKeyDown(const bool bDown)
	{
		ImGuiIO& IO = ImGui::GetIO();
		IO.AddKeyEvent(IO.ConfigMacOSXBehaviors ? ImGuiMod_Super : ImGuiMod_Ctrl, bDown);
		IO.AddKeyEvent(IO.ConfigMacOSXBehaviors ? ImGuiKey_LeftSuper : ImGuiKey_LeftCtrl, bDown);
	}

	void PressCtrlChord(HeadlessGUISession& Session, const ImGuiKey Key, const std::function<void()>& Draw)
	{
		ImGuiIO& IO = ImGui::GetIO();
		SetShortcutKeyDown(true);
		Session.RunFrame(Draw);
		IO.AddKeyEvent(Key, true);
		for (int i = 0; i < 3; i++)
			Session.RunFrame(Draw);
		IO.AddKeyEvent(Key, false);
		Session.RunFrame(Draw);
		SetShortcutKeyDown(false);
		Session.RunFrame(Draw);
	}

	// Lets more time pass than the double-click time, so the next click is a single click.
	void WaitLongerThanDoubleClick(HeadlessGUISession& Session, const std::function<void()>& Draw)
	{
		for (int i = 0; i < 25; i++)
			Session.RunFrame(Draw);
	}

	// A point of a wire, the same Hermite curve the area computes, with one tangent for both ends.
	ImVec2 GetWirePoint(const float T, const ImVec2 Begin, const ImVec2 End, const ImVec2 Tangent)
	{
		const float T2 = T * T;
		const float T3 = T2 * T;
		return Begin * (2.0f * T3 - 3.0f * T2 + 1.0f) + End * (-2.0f * T3 + 3.0f * T2) + Tangent * (2.0f * T3 - 3.0f * T2 + T);
	}

	// The tangent of a drawn wire: 160 * zoom, pointing back when the output is right of and below the input.
	ImVec2 GetDrawnWireTangent(const ImVec2 Begin, const ImVec2 End, const float Zoom)
	{
		ImVec2 Tangent = ImVec2(160.0f * Zoom, 0.0f);
		if (Begin.x >= End.x && Begin.y >= End.y)
			Tangent.x = -Tangent.x;

		return Tangent;
	}

	// The distance from the point to a wire of Steps straight pieces between the points at T = 0, 1 / Steps, ..., 1.
	float GetDistanceToWire(const ImVec2 Point, const ImVec2 Begin, const ImVec2 End, const ImVec2 Tangent, const int Steps)
	{
		float Result = FLT_MAX;
		for (int Step = 0; Step < Steps; Step++)
		{
			const ImVec2 PieceBegin = GetWirePoint(static_cast<float>(Step) / static_cast<float>(Steps), Begin, End, Tangent);
			const ImVec2 Piece = GetWirePoint(static_cast<float>(Step + 1) / static_cast<float>(Steps), Begin, End, Tangent) - PieceBegin;
			const float LengthSquared = Piece.x * Piece.x + Piece.y * Piece.y;
			float Along = LengthSquared > 0.0f ? ((Point.x - PieceBegin.x) * Piece.x + (Point.y - PieceBegin.y) * Piece.y) / LengthSquared : 0.0f;
			Along = std::max(0.0f, std::min(1.0f, Along));
			const ImVec2 Offset = Point - (PieceBegin + Piece * Along);
			Result = std::min(Result, std::sqrt(Offset.x * Offset.x + Offset.y * Offset.y));
		}

		return Result;
	}

	bool IsNearNodeOnScreen(const NodeArea* Area, const Node* NodeToCheck, const ImVec2 Point, const float Margin)
	{
		const ImVec2 Min = NodeToCheck->GetPosition() * Area->GetZoomFactor() + Area->GetRenderOffset() - ImVec2(Margin, Margin);
		const ImVec2 Max = Min + NodeToCheck->GetSize() * Area->GetZoomFactor() + ImVec2(Margin, Margin) * 2.0f;
		return Point.x >= Min.x && Point.x <= Max.x && Point.y >= Min.y && Point.y <= Max.y;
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
	SetShortcutKeyDown(true);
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
	SetShortcutKeyDown(false);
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

TEST(GUITests, UnfocusedArea_DragOnNode_MovesThatNodeNotTheOldSelection)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetSize(ImVec2(900.0f, 700.0f));
	Node* OldSelection = AddNodeWithSockets(Area, ImVec2(100.0f, 100.0f), false, false);
	Node* Dragged = AddNodeWithSockets(Area, ImVec2(500.0f, 100.0f), false, false);
	auto Draw = [&]() {
		Area->Update();
		DrawSidePanelButton();
	};
	Session.Click(ImVec2(800.0f, 600.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());
	ASSERT_TRUE(Area->AddSelected(OldSelection));

	Session.Click(SidePanelButtonCenter, 0, Draw);
	ASSERT_FALSE(Area->IsFocused());
	ASSERT_TRUE(Area->IsSelected(OldSelection));

	const ImVec2 OffsetBefore = Area->GetRenderOffset();
	const ImVec2 OnDragged = Dragged->GetPosition() + ImVec2(40.0f, 40.0f);
	Session.Drag(OnDragged, OnDragged + ImVec2(100.0f, 0.0f), Draw);
	EXPECT_TRUE(Area->IsFocused());
	EXPECT_EQ(OldSelection->GetPosition().x, 100.0f);
	EXPECT_EQ(Dragged->GetPosition().x, 600.0f);
	EXPECT_TRUE(Area->IsSelected(Dragged));
	EXPECT_FALSE(Area->IsSelected(OldSelection));
	EXPECT_EQ(Area->GetRenderOffset().x, OffsetBefore.x);
}

TEST(GUITests, UnfocusedArea_RightClick_OpensContextMenu)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetSize(ImVec2(900.0f, 700.0f));
	auto Draw = [&]() {
		Area->Update();
		DrawSidePanelButton();
	};
	Session.Click(SidePanelButtonCenter, 0, Draw);
	ASSERT_FALSE(Area->IsFocused());

	Session.Click(ImVec2(400.0f, 400.0f), 1, Draw);
	EXPECT_EQ(ImGui::GetCurrentContext()->OpenPopupStack.Size, 1);
}

TEST(GUITests, UnfocusedArea_MouseWheel_ZoomsWithoutTakingFocus)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetSize(ImVec2(900.0f, 700.0f));
	auto Draw = [&]() {
		Area->Update();
		DrawSidePanelButton();
	};
	Session.Click(SidePanelButtonCenter, 0, Draw);
	ASSERT_FALSE(Area->IsFocused());

	Session.MoveMouse(ImVec2(400.0f, 400.0f), Draw);
	const float ZoomBefore = Area->GetZoomFactor();
	ImGui::GetIO().AddMouseWheelEvent(0.0f, 1.0f);
	Session.RunFrame(Draw);
	EXPECT_NE(Area->GetZoomFactor(), ZoomBefore);
	EXPECT_FALSE(Area->IsFocused());
}

TEST(GUITests, CommentRename_Escape_ClosesEditorAndKeepsCaption)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	GroupComment* Comment = new GroupComment();
	Comment->SetCaption("Old");
	Comment->SetPosition(ImVec2(100.0f, 100.0f));
	Comment->SetSize(ImVec2(300.0f, 200.0f));
	ASSERT_TRUE(Area->AddGroupComment(Comment));
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	const ImVec2 OnCaption = ImVec2(250.0f, 125.0f);
	WaitLongerThanDoubleClick(Session, Draw);
	Session.Click(OnCaption, 0, Draw);
	Session.Click(OnCaption, 0, Draw);
	Session.RunFrame(Draw);
	ASSERT_TRUE(ImGui::GetIO().WantTextInput);

	ImGui::GetIO().AddInputCharactersUTF8("New");
	Session.RunFrame(Draw);
	PressKey(Session, ImGuiKey_Escape, Draw);
	Session.RunFrame(Draw);
	EXPECT_EQ(Comment->GetCaption(), "Old");
	EXPECT_FALSE(ImGui::GetIO().WantTextInput);

	// The editor is closed, so a single click on the caption only selects the comment and the typed text goes nowhere.
	WaitLongerThanDoubleClick(Session, Draw);
	Session.Click(OnCaption, 0, Draw);
	EXPECT_FALSE(ImGui::GetIO().WantTextInput);
	ImGui::GetIO().AddInputCharactersUTF8("Other");
	Session.RunFrame(Draw);
	PressKey(Session, ImGuiKey_Enter, Draw);
	Session.RunFrame(Draw);
	EXPECT_EQ(Comment->GetCaption(), "Old");
}

TEST(GUITests, ReadOnlyTextFieldInNode_CtrlCCopiesTheTextAndShortcutsKeepTheNode)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	ReadOnlyTextFieldNode* FieldNode = new ReadOnlyTextFieldNode();
	FieldNode->SetPosition(ImVec2(100.0f, 100.0f));
	FieldNode->SetSize(ImVec2(250.0f, 120.0f));
	ASSERT_TRUE(Area->AddNode(FieldNode));
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	ImGui::SetClipboardText("Before");
	Session.Click((FieldNode->FieldMin + FieldNode->FieldMax) * 0.5f, 0, Draw);
	ASSERT_TRUE(Area->IsSelected(FieldNode));
	// ImGui does not report a read-only field as text input.
	ASSERT_FALSE(ImGui::GetIO().WantTextInput);

	PressCtrlChord(Session, ImGuiKey_C, Draw);
	EXPECT_STREQ(ImGui::GetClipboardText(), "FieldText");
	PressCtrlChord(Session, ImGuiKey_X, Draw);
	PressKey(Session, ImGuiKey_Delete, Draw);
	ASSERT_EQ(Area->GetNodeCount(), 1);

	// A click on the body of the node ends the field, then Delete acts on the selected node again.
	Session.Click(ImVec2(320.0f, 200.0f), 0, Draw);
	ASSERT_TRUE(Area->IsSelected(FieldNode));
	PressKey(Session, ImGuiKey_Delete, Draw);
	EXPECT_EQ(Area->GetNodeCount(), 0);
}

TEST(GUITests, WireOverCommentCaption_Click_SelectsWireNotComment)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	GroupComment* Comment = new GroupComment();
	Comment->SetPosition(ImVec2(300.0f, 100.0f));
	Comment->SetSize(ImVec2(400.0f, 300.0f));
	ASSERT_TRUE(Area->AddGroupComment(Comment));
	// Both sockets are at the height of the caption, so the wire runs straight through it.
	Node* Source = AddNodeWithSockets(Area, ImVec2(50.0f, 74.0f), false, true);
	Node* Target = AddNodeWithSockets(Area, ImVec2(800.0f, 74.0f), true, false);
	ASSERT_TRUE(Area->TryToConnect(Source, 0, Target, 0));
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	const ImVec2 WireOverCaption = ImVec2(500.0f, GetSocketPosition(Area, Source, NodeSocket::SocketFlow::Output).y);
	Session.Click(WireOverCaption, 0, Draw);
	EXPECT_FALSE(Area->IsSelected(Comment));

	PressKey(Session, ImGuiKey_Delete, Draw);
	EXPECT_EQ(Area->GetConnectionCount(), 0);
	EXPECT_EQ(Area->GetGroupCommentCount(), 1);
}

TEST(GUITests, WireOverCommentCaption_DoubleClick_AddsRerouteNodeWithoutRename)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	GroupComment* Comment = new GroupComment();
	Comment->SetPosition(ImVec2(300.0f, 100.0f));
	Comment->SetSize(ImVec2(400.0f, 300.0f));
	ASSERT_TRUE(Area->AddGroupComment(Comment));
	Node* Source = AddNodeWithSockets(Area, ImVec2(50.0f, 74.0f), false, true);
	Node* Target = AddNodeWithSockets(Area, ImVec2(800.0f, 74.0f), true, false);
	ASSERT_TRUE(Area->TryToConnect(Source, 0, Target, 0));
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	const ImVec2 WireOverCaption = ImVec2(500.0f, GetSocketPosition(Area, Source, NodeSocket::SocketFlow::Output).y);
	WaitLongerThanDoubleClick(Session, Draw);
	Session.Click(WireOverCaption, 0, Draw);
	Session.Click(WireOverCaption, 0, Draw);
	Session.RunFrame(Draw);
	EXPECT_EQ(Area->GetRerouteConnectionCount(), 1);
	EXPECT_FALSE(ImGui::GetIO().WantTextInput);

	// A double-click on the caption 12 pixels below the wire still starts the rename.
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	WaitLongerThanDoubleClick(Session, Draw);
	Session.Click(WireOverCaption + ImVec2(-100.0f, 12.0f), 0, Draw);
	Session.Click(WireOverCaption + ImVec2(-100.0f, 12.0f), 0, Draw);
	Session.RunFrame(Draw);
	EXPECT_TRUE(ImGui::GetIO().WantTextInput);
}

TEST(GUITests, OverlappingComments_PressOnTopComment_DoesNotResizeCommentUnderIt)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	// Comments are drawn in the order they were added, so Top covers a part of Bottom.
	GroupComment* Bottom = new GroupComment();
	Bottom->SetPosition(ImVec2(100.0f, 100.0f));
	Bottom->SetSize(ImVec2(300.0f, 200.0f));
	ASSERT_TRUE(Area->AddGroupComment(Bottom));
	GroupComment* Top = new GroupComment();
	Top->SetPosition(ImVec2(300.0f, 200.0f));
	Top->SetSize(ImVec2(300.0f, 200.0f));
	ASSERT_TRUE(Area->AddGroupComment(Top));
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	// The right resize strip of Bottom spans x 389 to 396 and y 154 to 304, Top covers it from y 200 on.
	const ImVec2 StripNotCovered = ImVec2(392.5f, 180.0f);
	Session.Drag(StripNotCovered, StripNotCovered + ImVec2(40.0f, 0.0f), Draw);
	ASSERT_EQ(Bottom->GetSize().x, 340.0f);
	Bottom->SetSize(ImVec2(300.0f, 200.0f));
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);

	const ImVec2 StripUnderTopBody = ImVec2(392.5f, 280.0f);
	Session.MoveMouse(StripUnderTopBody, Draw);
	ASSERT_EQ(Area->GetHoveredGroupComment(), Top);
	Session.Drag(StripUnderTopBody, StripUnderTopBody + ImVec2(40.0f, 0.0f), Draw);
	EXPECT_EQ(Bottom->GetSize().x, 300.0f);
	EXPECT_EQ(Top->GetSize().x, 300.0f);
}

TEST(GUITests, CtrlClickOnSecondWire_KeepsFirstWireSelected)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	Node* FirstSource = AddNodeWithSockets(Area, ImVec2(100.0f, 100.0f), false, true);
	Node* FirstTarget = AddNodeWithSockets(Area, ImVec2(600.0f, 100.0f), true, false);
	Node* SecondSource = AddNodeWithSockets(Area, ImVec2(100.0f, 400.0f), false, true);
	Node* SecondTarget = AddNodeWithSockets(Area, ImVec2(600.0f, 400.0f), true, false);
	ASSERT_TRUE(Area->TryToConnect(FirstSource, 0, FirstTarget, 0));
	ASSERT_TRUE(Area->TryToConnect(SecondSource, 0, SecondTarget, 0));
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	const ImVec2 OnFirstWire = (GetSocketPosition(Area, FirstSource, NodeSocket::SocketFlow::Output) + GetSocketPosition(Area, FirstTarget, NodeSocket::SocketFlow::Input)) * 0.5f;
	const ImVec2 OnSecondWire = (GetSocketPosition(Area, SecondSource, NodeSocket::SocketFlow::Output) + GetSocketPosition(Area, SecondTarget, NodeSocket::SocketFlow::Input)) * 0.5f;
	Session.Click(OnFirstWire, 0, Draw);

	SetShortcutKeyDown(true);
	Session.RunFrame(Draw);
	Session.Click(OnSecondWire, 0, Draw);
	SetShortcutKeyDown(false);
	Session.RunFrame(Draw);

	// Delete removes every selected wire.
	PressKey(Session, ImGuiKey_Delete, Draw);
	EXPECT_EQ(Area->GetConnectionCount(), 0);
}

TEST(GUITests, RubberBand_EdgesInLineWithWirePieces_SelectsOnlyWiresItTouches)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	// The two Style Demonstration nodes of the example application with their four wires.
	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	CustomNodeStyleDemonstration* Left = new CustomNodeStyleDemonstration();
	Left->SetPosition(ImVec2(10.0f, 250.0f));
	Left->SetSize(Left->GetSize() + ImVec2(80.0f, 10.0f));
	ASSERT_TRUE(Area->AddNode(Left));
	CustomNodeStyleDemonstration* Right = new CustomNodeStyleDemonstration();
	Right->SetPosition(ImVec2(300.0f, 250.0f));
	ASSERT_TRUE(Area->AddNode(Right));
	for (int i = 0; i < 4; i++)
		ASSERT_TRUE(Area->TryToConnect(Left, i, Right, i));
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	// The band test cuts a wire into 16 pieces, with the input 80 pixels right of a whole-pixel output the pieces end every 5 pixels.
	const ImVec2 Output = Area->SocketToPosition(Left, Left->GetSocketIDByIndex(0, NodeSocket::SocketFlow::Output));
	const ImVec2 Input = Area->SocketToPosition(Right, Right->GetSocketIDByIndex(0, NodeSocket::SocketFlow::Input));
	ASSERT_EQ(Input.x - Output.x, 80.0f);
	ASSERT_EQ(Output.x, static_cast<float>(static_cast<int>(Output.x)));

	// Draws a band with Shift held and returns how many wires Delete removes, then restores the wires.
	auto WiresSelectedByBand = [&](const ImVec2 From, const ImVec2 To) {
		ImGuiIO& IO = ImGui::GetIO();
		IO.AddKeyEvent(ImGuiMod_Shift, true);
		IO.AddKeyEvent(ImGuiKey_LeftShift, true);
		Session.RunFrame(Draw);
		Session.MoveMouse(From, Draw);
		Session.SetMouseButton(0, true, Draw);
		for (int Step = 1; Step <= 6; Step++)
			Session.MoveMouse(From + (To - From) * (static_cast<float>(Step) / 6.0f), Draw);
		Session.SetMouseButton(0, false, Draw);
		IO.AddKeyEvent(ImGuiKey_LeftShift, false);
		IO.AddKeyEvent(ImGuiMod_Shift, false);
		Session.RunFrame(Draw);

		const size_t ConnectionsBefore = Area->GetConnectionCount();
		PressKey(Session, ImGuiKey_Delete, Draw);
		const size_t Removed = ConnectionsBefore - Area->GetConnectionCount();
		for (int i = 0; i < 4; i++)
			Area->TryToConnect(Left, i, Right, i);
		Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
		return Removed;
	};

	// Edges at a piece end, 15 pixels above the top wire.
	EXPECT_EQ(WiresSelectedByBand(Output + ImVec2(35.0f, -40.0f), Output + ImVec2(40.0f, -15.0f)), 0);
	// A band without width.
	EXPECT_EQ(WiresSelectedByBand(Output + ImVec2(38.0f, -40.0f), Output + ImVec2(38.0f, -15.0f)), 0);
	// A band across the four wires selects them.
	EXPECT_EQ(WiresSelectedByBand(Output + ImVec2(38.0f, -40.0f), Output + ImVec2(42.0f, 100.0f)), 4);
}

TEST(GUITests, CommentResizeEdge_CommentSelectedWithItsNode_ResizesCommentAndMovesNothing)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	GroupComment* Comment = new GroupComment();
	Comment->SetPosition(ImVec2(100.0f, 100.0f));
	Comment->SetSize(ImVec2(300.0f, 200.0f));
	ASSERT_TRUE(Area->AddGroupComment(Comment));
	Node* Inside = AddNodeWithSockets(Area, ImVec2(150.0f, 150.0f), false, false);
	Inside->SetSize(ImVec2(100.0f, 60.0f));
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());
	ASSERT_TRUE(Area->AddSelected(Comment));
	ASSERT_TRUE(Area->AddSelected(Inside));

	// The resize strip of the right edge spans x 389 to 396, below the caption.
	const ImVec2 RightEdge = ImVec2(392.5f, 270.0f);
	Session.Drag(RightEdge, RightEdge + ImVec2(40.0f, 0.0f), Draw);
	EXPECT_EQ(Comment->GetSize().x, 340.0f);
	EXPECT_EQ(Comment->GetPosition().x, 100.0f);
	EXPECT_EQ(Inside->GetPosition().x, 150.0f);
	EXPECT_TRUE(Area->IsSelected(Comment));
	EXPECT_TRUE(Area->IsSelected(Inside));
}

TEST(GUITests, WireDrag_FromNodeSelectedWithItsComment_ConnectsAndMovesNothing)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	GroupComment* Comment = new GroupComment();
	Comment->SetPosition(ImVec2(50.0f, 50.0f));
	Comment->SetSize(ImVec2(300.0f, 200.0f));
	ASSERT_TRUE(Area->AddGroupComment(Comment));
	Node* Source = AddNodeWithSockets(Area, ImVec2(100.0f, 100.0f), false, true);
	Source->SetSize(ImVec2(150.0f, 80.0f));
	Node* Target = AddNodeWithSockets(Area, ImVec2(600.0f, 100.0f), true, false);
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());
	// The comment and its only node are selected, as after a rubber band around them.
	ASSERT_TRUE(Area->AddSelected(Comment));
	ASSERT_TRUE(Area->AddSelected(Source));

	Session.Drag(GetSocketPosition(Area, Source, NodeSocket::SocketFlow::Output), GetSocketPosition(Area, Target, NodeSocket::SocketFlow::Input), Draw);
	EXPECT_EQ(Area->GetConnectionCount(), 1);
	EXPECT_EQ(Comment->GetPosition().x, 50.0f);
	EXPECT_EQ(Comment->GetPosition().y, 50.0f);
	EXPECT_EQ(Source->GetPosition().x, 100.0f);
}

TEST(GUITests, RightClick_UnselectedNodeWithOwnContextMenuWhileOtherNodesSelected_OpensOwnMenu)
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
	Node* FirstOther = AddNodeWithSockets(Area, ImVec2(500.0f, 100.0f), false, false);
	Node* SecondOther = AddNodeWithSockets(Area, ImVec2(500.0f, 400.0f), false, false);
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());
	ASSERT_TRUE(Area->AddSelected(FirstOther));
	ASSERT_TRUE(Area->AddSelected(SecondOther));

	Session.Click(ImVec2(200.0f, 200.0f), 1, Draw);
	for (int i = 0; i < 3; i++)
		Session.RunFrame(Draw);

	EXPECT_EQ(MenuNode->OpenContextMenuCalls, 1);
	EXPECT_TRUE(MenuNode->bMenuShownInLastDraw);
	EXPECT_EQ(ImGui::GetCurrentContext()->OpenPopupStack.Size, 1);
	EXPECT_TRUE(Area->IsSelected(MenuNode));
	EXPECT_EQ(Area->GetSelected().size(), 1);
}

TEST(GUITests, MouseWheelOverArea_InScrollableHost_ZoomsWithoutScrollingTheHost)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	// A host with a toolbar above the area and more content below it, so the host window can scroll.
	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetPosition(ImVec2(0.0f, 60.0f));
	Area->SetSize(ImVec2(900.0f, 600.0f));
	ImVec2 ToolbarPosition;
	auto Draw = [&]() {
		ImGui::Button("Toolbar button", ImVec2(200.0f, 30.0f));
		ToolbarPosition = ImGui::GetItemRectMin();
		Area->Update();
		ImGui::Dummy(ImVec2(100.0f, 1200.0f));
	};
	Session.Click(ImVec2(800.0f, 500.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());
	ImGuiWindow* HostWindow = ImGui::FindWindowByName("Host");
	ASSERT_NE(HostWindow, nullptr);
	ASSERT_GT(HostWindow->ScrollMax.y, 0.0f);

	Session.MoveMouse(ImVec2(450.0f, 360.0f), Draw);
	const ImVec2 ToolbarBefore = ToolbarPosition;
	const float ZoomBefore = Area->GetZoomFactor();
	for (int i = 0; i < 2; i++)
	{
		ImGui::GetIO().AddMouseWheelEvent(0.0f, -1.0f);
		Session.RunFrame(Draw);
	}
	Session.RunFrame(Draw);
	EXPECT_NE(Area->GetZoomFactor(), ZoomBefore);
	EXPECT_EQ(HostWindow->Scroll.y, 0.0f);
	EXPECT_EQ(ToolbarPosition.y, ToolbarBefore.y);

	// Over the toolbar the wheel still scrolls the host window.
	Session.MoveMouse(ToolbarPosition + ImVec2(100.0f, 15.0f), Draw);
	ImGui::GetIO().AddMouseWheelEvent(0.0f, -1.0f);
	Session.RunFrame(Draw);
	Session.RunFrame(Draw);
	EXPECT_GT(HostWindow->Scroll.y, 0.0f);
}

TEST(GUITests, RubberBand_OverLeftOrTopPartOfRoundNodeAndRerouteNode_SelectsThem)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	Node* Source = AddNodeWithSockets(Area, ImVec2(100.0f, 100.0f), false, true);
	Node* Target = AddNodeWithSockets(Area, ImVec2(900.0f, 100.0f), true, false);
	ASSERT_TRUE(Area->TryToConnect(Source, 0, Target, 0));
	// Drawn as a circle with a radius of 7.5 around (400, 450).
	RerouteNode* Reroute = Area->AddRerouteNodeToConnection(Source, 0, Target, 0, 0, ImVec2(400.0f, 450.0f));
	ASSERT_NE(Reroute, nullptr);
	// Drawn and hovered as a circle with a radius of 72 around (686, 556).
	Node* RoundNode = new Node();
	RoundNode->SetStyle(CIRCLE);
	RoundNode->SetPosition(ImVec2(650.0f, 520.0f));
	ASSERT_TRUE(Area->AddNode(RoundNode));
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	// Draws a band with Shift held and returns whether it selected the element, then clears the selection.
	auto IsSelectedByBand = [&](const ImVec2 From, const ImVec2 To, const auto* Element) {
		ImGuiIO& IO = ImGui::GetIO();
		IO.AddKeyEvent(ImGuiMod_Shift, true);
		IO.AddKeyEvent(ImGuiKey_LeftShift, true);
		Session.RunFrame(Draw);
		Session.MoveMouse(From, Draw);
		Session.SetMouseButton(0, true, Draw);
		for (int Step = 1; Step <= 4; Step++)
			Session.MoveMouse(From + (To - From) * (static_cast<float>(Step) / 4.0f), Draw);
		Session.SetMouseButton(0, false, Draw);
		IO.AddKeyEvent(ImGuiKey_LeftShift, false);
		IO.AddKeyEvent(ImGuiMod_Shift, false);
		Session.RunFrame(Draw);

		const bool bSelected = Area->IsSelected(Element);
		Area->UnSelectAll();
		Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
		return bSelected;
	};

	EXPECT_TRUE(IsSelectedByBand(ImVec2(360.0f, 430.0f), ImVec2(399.0f, 470.0f), Reroute));
	EXPECT_TRUE(IsSelectedByBand(ImVec2(380.0f, 400.0f), ImVec2(420.0f, 447.0f), Reroute));
	EXPECT_TRUE(IsSelectedByBand(ImVec2(600.0f, 530.0f), ImVec2(645.0f, 580.0f), RoundNode));
	EXPECT_TRUE(IsSelectedByBand(ImVec2(660.0f, 470.0f), ImVec2(710.0f, 500.0f), RoundNode));
	// Inside the square around the round node, but off its circle.
	EXPECT_FALSE(IsSelectedByBand(ImVec2(600.0f, 470.0f), ImVec2(625.0f, 495.0f), RoundNode));
}

TEST(GUITests, WireDrag_FromNodeSelectedWithAnotherNode_ConnectsAndMovesNothing)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	Node* Source = AddNodeWithSockets(Area, ImVec2(100.0f, 100.0f), false, true);
	Node* Other = AddNodeWithSockets(Area, ImVec2(100.0f, 400.0f), false, true);
	Node* Target = AddNodeWithSockets(Area, ImVec2(600.0f, 100.0f), true, false);
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());
	// Two nodes are selected, as after a rubber band or a Ctrl+click.
	ASSERT_TRUE(Area->AddSelected(Source));
	ASSERT_TRUE(Area->AddSelected(Other));

	Session.Drag(GetSocketPosition(Area, Source, NodeSocket::SocketFlow::Output), GetSocketPosition(Area, Target, NodeSocket::SocketFlow::Input), Draw);
	EXPECT_EQ(Area->GetConnectionCount(), 1);
	EXPECT_EQ(Source->GetPosition().x, 100.0f);
	EXPECT_EQ(Source->GetPosition().y, 100.0f);
	EXPECT_EQ(Other->GetPosition().x, 100.0f);
	EXPECT_EQ(Other->GetPosition().y, 400.0f);
	EXPECT_TRUE(Area->IsSelected(Source));
	EXPECT_TRUE(Area->IsSelected(Other));
}

TEST(GUITests, WireDrag_FromOutputAtItsConnectionLimit_DoesNotStart)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	Node* Source = AddNodeWithSockets(Area, ImVec2(100.0f, 100.0f), false, true);
	Node* ConnectedTarget = AddNodeWithSockets(Area, ImVec2(600.0f, 100.0f), true, false);
	Node* FreeTarget = AddNodeWithSockets(Area, ImVec2(600.0f, 400.0f), true, false);
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	NodeSocket* SourceSocket = Source->GetSocketByIndex(0, NodeSocket::SocketFlow::Output);
	const ImVec2 SourceOutput = GetSocketPosition(Area, Source, NodeSocket::SocketFlow::Output);
	const ImVec2 FreeInput = GetSocketPosition(Area, FreeTarget, NodeSocket::SocketFlow::Input);
	auto DragAndLiftTheLimitBeforeRelease = [&]() {
		Session.MoveMouse(SourceOutput, Draw);
		Session.SetMouseButton(0, true, Draw);
		Session.MoveMouse((SourceOutput + FreeInput) * 0.5f, Draw);
		Session.MoveMouse(FreeInput, Draw);
		SourceSocket->SetMaxConnections(UINT_MAX);
		Session.SetMouseButton(0, false, Draw);
		Session.RunFrame(Draw);
	};

	ASSERT_TRUE(Area->TryToConnect(Source, 0, ConnectedTarget, 0));
	SourceSocket->SetMaxConnections(1);
	DragAndLiftTheLimitBeforeRelease();
	EXPECT_FALSE(Area->IsConnected(Source, 0, FreeTarget, 0));
	EXPECT_EQ(Area->GetConnectionCount(), 1);

	// Control: with one more free place the same drag starts and connects.
	SourceSocket->SetMaxConnections(2);
	DragAndLiftTheLimitBeforeRelease();
	EXPECT_TRUE(Area->IsConnected(Source, 0, FreeTarget, 0));
	EXPECT_EQ(Area->GetConnectionCount(), 2);
}

TEST(GUITests, DragFromSocketThatStartsNoWire_MovesNothing)
{
	for (const NodeSocket::SocketFlow Flow : { NodeSocket::SocketFlow::Input, NodeSocket::SocketFlow::Output })
	{
		for (const bool bSelectedBefore : { false, true })
		{
			SCOPED_TRACE(std::string(Flow == NodeSocket::SocketFlow::Input ? "Input" : "Output at its limit") + (bSelectedBefore ? ", node, other node and comment selected before" : ", nothing selected before"));
			NODE_SYSTEM.Clear();
			HeadlessGUISession Session;
			Session.CreateContext();
			NODE_SYSTEM.Initialize(false);

			NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
			Area->SetIsFillingWindow(true);
			Node* Pulled = AddNodeWithSockets(Area, ImVec2(400.0f, 200.0f), true, true);
			Node* Target = AddNodeWithSockets(Area, ImVec2(800.0f, 200.0f), true, false);
			Node* Other = AddNodeWithSockets(Area, ImVec2(100.0f, 500.0f), false, true);
			GroupComment* Comment = new GroupComment();
			Comment->SetPosition(ImVec2(700.0f, 450.0f));
			Comment->SetSize(ImVec2(200.0f, 150.0f));
			ASSERT_TRUE(Area->AddGroupComment(Comment));
			auto Draw = [&]() { Area->Update(); };
			Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
			ASSERT_TRUE(Area->IsFocused());

			ASSERT_TRUE(Area->TryToConnect(Pulled, 0, Target, 0));
			Pulled->GetSocketByIndex(0, NodeSocket::SocketFlow::Output)->SetMaxConnections(1);
			if (bSelectedBefore)
			{
				ASSERT_TRUE(Area->AddSelected(Pulled));
				ASSERT_TRUE(Area->AddSelected(Other));
				ASSERT_TRUE(Area->AddSelected(Comment));
			}

			const ImVec2 SocketPosition = GetSocketPosition(Area, Pulled, Flow);
			Session.Drag(SocketPosition, SocketPosition + ImVec2(60.0f, 180.0f), Draw);
			EXPECT_EQ(Pulled->GetPosition().x, 400.0f);
			EXPECT_EQ(Pulled->GetPosition().y, 200.0f);
			EXPECT_EQ(Other->GetPosition().x, 100.0f);
			EXPECT_EQ(Other->GetPosition().y, 500.0f);
			EXPECT_EQ(Comment->GetPosition().x, 700.0f);
			EXPECT_EQ(Comment->GetPosition().y, 450.0f);
			EXPECT_EQ(Area->GetConnectionCount(), 1);

			// Control: the next drag, from the middle of the node, moves it.
			const ImVec2 NodeMiddle = ImVec2(400.0f, 200.0f) + Pulled->GetSize() * 0.5f;
			Session.Drag(NodeMiddle, NodeMiddle + ImVec2(0.0f, 100.0f), Draw);
			EXPECT_NE(Pulled->GetPosition().y, 200.0f);
		}
	}

	NODE_SYSTEM.Clear();
}

TEST(GUITests, ZoomedArea_HostWidgetLaidOutAfterTheArea_KeepsItsPlace)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	// The host lays out a button after the area in the normal flow, as a panel under the graph.
	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetSize(ImVec2(900.0f, 500.0f));
	float AreaBottom = 0.0f;
	float ButtonTop = 0.0f;
	auto Draw = [&]() {
		Area->Update();
		AreaBottom = ImGui::GetItemRectMax().y;
		ImGui::Button("After the area", ImVec2(200.0f, 30.0f));
		ButtonTop = ImGui::GetItemRectMin().y;
	};
	Session.RunFrame(Draw);
	// The host's own item spacing separates the button from the area.
	EXPECT_EQ(ButtonTop - AreaBottom, ImGui::GetStyle().ItemSpacing.y);
	const float ButtonTopAtZoomOne = ButtonTop;

	for (const float Zoom : { 0.2f, 2.0f, 5.0f })
	{
		Area->SetZoomFactor(Zoom);
		Session.RunFrame(Draw);
		EXPECT_EQ(ButtonTop, ButtonTopAtZoomOne) << "Zoom " << Zoom;
	}
}

TEST(GUITests, LowestZoom_ClickBesideEndOfSteepWire_SelectsNothing)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	Node* Source = AddNodeWithSockets(Area, ImVec2(100.0f, 100.0f), false, true);
	Node* Target = AddNodeWithSockets(Area, ImVec2(1600.0f, 2600.0f), true, false);
	ASSERT_TRUE(Area->TryToConnect(Source, 0, Target, 0));
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 680.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	// Zoomed out with the wheel to the lowest zoom, where a wire is cut into only 3 pieces.
	Session.MoveMouse(ImVec2(20.0f, 20.0f), Draw);
	for (int i = 0; i < 10; i++)
	{
		ImGui::GetIO().AddMouseWheelEvent(0.0f, -1.0f);
		Session.RunFrame(Draw);
	}
	Session.RunFrame(Draw);
	const float Zoom = Area->GetZoomFactor();
	ASSERT_NEAR(Zoom, 0.2f, 0.001f);
	const int Steps = static_cast<int>(16.0f * Zoom);
	const ImVec2 Begin = GetSocketPosition(Area, Source, NodeSocket::SocketFlow::Output);
	const ImVec2 End = GetSocketPosition(Area, Target, NodeSocket::SocketFlow::Input);
	const ImVec2 Tangent = GetDrawnWireTangent(Begin, End, Zoom);

	// The curve continued past the end of the wire bends away from it. Its point farthest from the drawn wire, outside of the nodes.
	const ImVec2 PastTheEnd = GetWirePoint(static_cast<float>(Steps + 1) / static_cast<float>(Steps), Begin, End, Tangent);
	ImVec2 BesideWire = End;
	float BesideWireDistance = 0.0f;
	for (int i = 1; i <= 20; i++)
	{
		const ImVec2 Candidate = End + (PastTheEnd - End) * (static_cast<float>(i) / 20.0f);
		if (IsNearNodeOnScreen(Area, Source, Candidate, 8.0f) || IsNearNodeOnScreen(Area, Target, Candidate, 8.0f))
			continue;

		const float Distance = GetDistanceToWire(Candidate, Begin, End, Tangent, Steps);
		if (Distance > BesideWireDistance)
		{
			BesideWireDistance = Distance;
			BesideWire = Candidate;
		}
	}
	ASSERT_GT(BesideWireDistance, 15.0f);

	// A click on the drawn wire selects it.
	const ImVec2 OnWire = (GetWirePoint(1.0f / Steps, Begin, End, Tangent) + GetWirePoint(2.0f / Steps, Begin, End, Tangent)) * 0.5f;
	Session.Click(OnWire, 0, Draw);
	PressKey(Session, ImGuiKey_Delete, Draw);
	ASSERT_EQ(Area->GetConnectionCount(), 0);
	ASSERT_TRUE(Area->TryToConnect(Source, 0, Target, 0));

	WaitLongerThanDoubleClick(Session, Draw);
	Session.Click(BesideWire, 0, Draw);
	PressKey(Session, ImGuiKey_Delete, Draw);
	EXPECT_EQ(Area->GetConnectionCount(), 1);
	if (Area->GetConnectionCount() == 0)
		ASSERT_TRUE(Area->TryToConnect(Source, 0, Target, 0));

	WaitLongerThanDoubleClick(Session, Draw);
	Session.Click(BesideWire, 0, Draw);
	Session.Click(BesideWire, 0, Draw);
	EXPECT_EQ(Area->GetRerouteConnectionCount(), 0);
}

TEST(GUITests, RubberBand_SmallBands_SelectWireOnlyWhereItIsDrawn)
{
	NODE_SYSTEM.Clear();
	HeadlessGUISession Session;
	Session.CreateContext();
	NODE_SYSTEM.Initialize(false);

	NodeArea* Area = NODE_SYSTEM.CreateNodeArea();
	Area->SetIsFillingWindow(true);
	// The output right of and below the input: a backward wire.
	Node* Source = AddNodeWithSockets(Area, ImVec2(700.0f, 400.0f), false, true);
	Node* Target = AddNodeWithSockets(Area, ImVec2(100.0f, 100.0f), true, false);
	ASSERT_TRUE(Area->TryToConnect(Source, 0, Target, 0));
	auto Draw = [&]() { Area->Update(); };
	Session.Click(ImVec2(1200.0f, 700.0f), 0, Draw);
	ASSERT_TRUE(Area->IsFocused());

	// Draws a band with Shift held and returns how many wires Delete removes, then connects the wire again.
	auto WiresRemovedAfterBand = [&](const ImVec2 From, const ImVec2 To) {
		ImGuiIO& IO = ImGui::GetIO();
		IO.AddKeyEvent(ImGuiMod_Shift, true);
		IO.AddKeyEvent(ImGuiKey_LeftShift, true);
		Session.RunFrame(Draw);
		Session.MoveMouse(From, Draw);
		Session.SetMouseButton(0, true, Draw);
		for (int Step = 1; Step <= 4; Step++)
			Session.MoveMouse(From + (To - From) * (static_cast<float>(Step) / 4.0f), Draw);
		Session.SetMouseButton(0, false, Draw);
		IO.AddKeyEvent(ImGuiKey_LeftShift, false);
		IO.AddKeyEvent(ImGuiMod_Shift, false);
		Session.RunFrame(Draw);

		const size_t ConnectionsBefore = Area->GetConnectionCount();
		PressKey(Session, ImGuiKey_Delete, Draw);
		const size_t Removed = ConnectionsBefore - Area->GetConnectionCount();
		if (Area->GetConnectionCount() == 0)
			Area->TryToConnect(Source, 0, Target, 0);
		Area->UnSelectAll();
		Session.RunFrame(Draw);
		return Removed;
	};

	// The rubber band used to test the wire as a curve with tangents (80, 0). Small bands go on the drawn wire where that curve is
	// farthest from it, and on that curve where the drawn wire is farthest from it.
	auto CheckBands = [&](const char* CaseName) {
		Session.MoveMouse(ImVec2(1200.0f, 700.0f), Draw);
		Session.RunFrame(Draw);
		const float Zoom = Area->GetZoomFactor();
		const int Steps = static_cast<int>(16.0f * Zoom);
		const ImVec2 Begin = GetSocketPosition(Area, Source, NodeSocket::SocketFlow::Output);
		const ImVec2 End = GetSocketPosition(Area, Target, NodeSocket::SocketFlow::Input);
		const ImVec2 DrawnTangent = GetDrawnWireTangent(Begin, End, Zoom);
		const ImVec2 OldBandTangent = ImVec2(80.0f, 0.0f);

		auto FarthestPoint = [&](const ImVec2 AlongTangent, const ImVec2 OtherTangent, float& OutDistance) {
			ImVec2 Result = Begin;
			OutDistance = 0.0f;
			for (int Sample = 0; Sample <= 10 * Steps; Sample++)
			{
				const ImVec2 Point = GetWirePoint(static_cast<float>(Sample) / static_cast<float>(10 * Steps), Begin, End, AlongTangent);
				if (IsNearNodeOnScreen(Area, Source, Point, 12.0f) || IsNearNodeOnScreen(Area, Target, Point, 12.0f))
					continue;

				const float Distance = GetDistanceToWire(Point, Begin, End, OtherTangent, Steps);
				if (Distance > OutDistance)
				{
					OutDistance = Distance;
					Result = Point;
				}
			}

			return Result;
		};

		float OnWireDistance = 0.0f;
		float BesideWireDistance = 0.0f;
		const ImVec2 OnWire = FarthestPoint(DrawnTangent, OldBandTangent, OnWireDistance);
		const ImVec2 BesideWire = FarthestPoint(OldBandTangent, DrawnTangent, BesideWireDistance);
		ASSERT_GT(OnWireDistance, 6.0f) << CaseName;
		ASSERT_GT(BesideWireDistance, 6.0f) << CaseName;

		const ImVec2 HalfBand = ImVec2(3.0f, 3.0f);
		EXPECT_EQ(WiresRemovedAfterBand(OnWire - HalfBand, OnWire + HalfBand), 1) << CaseName;
		EXPECT_EQ(WiresRemovedAfterBand(BesideWire - HalfBand, BesideWire + HalfBand), 0) << CaseName;
	};

	CheckBands("Backward wire at zoom 1");

	// A forward wire, zoomed in with the wheel and placed on screen again.
	Session.MoveMouse(ImVec2(20.0f, 20.0f), Draw);
	for (int i = 0; i < 20 && Area->GetZoomFactor() < 2.0f; i++)
	{
		ImGui::GetIO().AddMouseWheelEvent(0.0f, 1.0f);
		Session.RunFrame(Draw);
	}
	Session.RunFrame(Draw);
	const float Zoom = Area->GetZoomFactor();
	const ImVec2 Offset = Area->GetRenderOffset();
	Source->SetPosition((ImVec2(60.0f, 60.0f) - Offset) / Zoom);
	Target->SetPosition((ImVec2(760.0f, 380.0f) - Offset) / Zoom);
	CheckBands("Forward wire zoomed in");
}