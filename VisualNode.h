#pragma once

#include "VisualNodeSocket.h"

namespace VisNodeSys
{
	enum NODE_STYLE
	{
		DEFAULT = 0,
		CIRCLE = 1
	};

#define NODE_NAME_MAX_LENGTH 1024
#define NODE_TITLE_HEIGHT 30.0f
#define NODE_DIAMETER 72.0f
#define NODE_HEIGHT_PER_SOCKET 40

	enum NODE_SOCKET_EVENT
	{
		CONNECTED = 0,
		DISCONNECTED = 1,
		DESTRUCTION = 2,
		UPDATE = 3,
		EXECUTE = 4
	};

	class VISUAL_NODE_SYSTEM_API Node
	{
	protected:
		friend class NodeFactory;
		friend class NodeSystem;
		friend class NodeArea;
		friend class LinkNode;

		virtual ~Node();

		NodeArea* ParentArea = nullptr;
		FEUUID ID;
		ImVec2 Position;
		ImVec2 Size;

		ImVec2 ClientRegionMin;
		ImVec2 ClientRegionMax;

		std::string Name;
		std::string Type;
		bool bShouldBeDestroyed = false;

		bool bCouldBeDestroyedByUser = true;
		bool bCouldBeCopiedByUser = true;
		bool bCouldBeMovedByUser = true;

		std::vector<NodeSocket*> Input;
		std::vector<NodeSocket*> Output;

		ImVec2 LeftTop;
		ImVec2 RightBottom;

		ImColor TitleBackgroundColor = ImColor(120, 150, 25);
		ImColor TitleBackgroundColorHovered = ImColor(140, 190, 35);

		bool bHovered = false;
		void SetIsHovered(bool bNewValue);

		NODE_STYLE Style = DEFAULT;
		bool bRenderTitleBar = true;
		// -1.0f means no override, use default value based on node style.
		float MaxInputLabelWidth = -1.0f;
		float MaxOutputLabelWidth = -1.0f;
		float TitleBarAvailableWidth = -1.0f;
		float TitleBarHeight = -1.0f;

		virtual void Draw();
		virtual bool IsValidAsNewConnection(NodeSocket* OwnSocket, NodeSocket* CandidateSocket);
		virtual bool CanConnect(NodeSocket* OwnSocket, NodeSocket* CandidateSocket, char** MsgToUser = nullptr);
		virtual void SocketEvent(NodeSocket* OwnSocket, NodeSocket* ConnectedSocket, NODE_SOCKET_EVENT EventType);
		virtual bool OpenContextMenu();

		void UpdateClientRegion();

		static bool IsNodeWithIDInList(const FEUUID& ID, std::vector<Node*> List);
		// JSON has no NaN, it is saved as null and is read back as NaN.
		static bool ReadFloatFromJson(const Json::Value& Value, float& Result);

		bool ShouldProceedWithLoading(const Json::Value& Json) const;
	public:
		Node(const FEUUID& ID = FEUUID());
		Node(const Node& Other);
		Node& operator=(const Node& Other) = delete;

		FEUUID GetID() const;

		ImVec2 GetPosition() const;
		void SetPosition(ImVec2 NewValue);

		ImVec2 GetSize() const;
		void SetSize(ImVec2 NewValue);

		ImVec2 GetClientRegionSize();
		ImVec2 GetClientRegionPosition();

		virtual const std::string& GetName() const;
		virtual void SetName(std::string NewValue);

		const std::string& GetType() const;
		
		NODE_STYLE GetStyle() const;
		void SetStyle(NODE_STYLE NewValue);

		float GetMaxInputLabelWidth() const;
		void  SetMaxInputLabelWidth(float NewValue);

		float GetMaxOutputLabelWidth() const;
		void  SetMaxOutputLabelWidth(float NewValue);

		float GetTitleBarHeight() const;
		void SetTitleBarHeight(float NewValue);

		float GetTitleBarAvailableWidth() const;
		void SetTitleBarAvailableWidth(float NewValue);

		bool GetRenderTitleBar() const;
		void SetRenderTitleBar(bool bNewValue);

		virtual bool AddSocket(NodeSocket* Socket);
		virtual bool DeleteSocket(NodeSocket* Socket);
		virtual bool DeleteSocket(const FEUUID& SocketID);

		virtual Json::Value ToJson();
		virtual bool FromJson(const Json::Value& Json);

		NodeSocket* GetSocketByID(const FEUUID& SocketID) const;
		size_t GetSocketIndexByID(const FEUUID& SocketID) const;

		NodeSocket* GetSocketByIndex(size_t SocketIndex, NodeSocket::SocketFlow FlowDirection) const;
		FEUUID GetSocketIDByIndex(size_t SocketIndex, NodeSocket::SocketFlow FlowDirection) const;

		size_t GetInputSocketCount() const;
		std::vector<std::pair<size_t, std::vector<std::string>>> GetInputSocketTypes() const;
		std::vector<Node*> GetNodesConnectedToInput() const;

		size_t GetOutputSocketCount() const;
		std::vector<std::pair<size_t, std::vector<std::string>>> GetOutputSocketTypes() const;
		std::vector<Node*> GetNodesConnectedToOutput() const;

		bool IsHovered() const;

		bool CouldBeMoved() const;
		void SetCouldBeMoved(bool bNewValue);

		bool CouldBeDestroyed() const;

		NodeArea* GetParentArea() const;
	};
}