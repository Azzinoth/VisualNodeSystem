#include "GUITests.h"
using namespace VisNodeSys;

#include <cstdlib>
#include <cstring>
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