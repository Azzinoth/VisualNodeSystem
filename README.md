<div align="center">
	<h1> Visual Node System </h1>
	<img src="https://github.com/Azzinoth/VisualNodeSystem/actions/workflows/Build.yml/badge.svg" alt="Build Status">
	<img src="https://github.com/Azzinoth/VisualNodeSystem/actions/workflows/ContinuousIntegration_Windows.yml/badge.svg" alt="Continuous Integration Windows">
	<img src="https://github.com/Azzinoth/VisualNodeSystem/actions/workflows/ContinuousIntegration_Linux.yml/badge.svg" alt="Continuous Integration Linux">
	<img src="https://github.com/Azzinoth/VisualNodeSystem/actions/workflows/ContinuousIntegration_MacOS.yml/badge.svg" alt="Continuous Integration MacOS">
	<img src="https://github.com/Azzinoth/VisualNodeSystem/actions/workflows/ContinuousIntegration_Web.yml/badge.svg" alt="Continuous Integration Web">
	<h3><a href="https://azzinoth.github.io/VisualNodeSystem-Example/">Try the live demo in your browser</a></h3>
	<sub>Needs a browser with WebGPU support.</sub>
</div>

This library provides a powerful framework for creating and managing visual node systems. These are typically used in graphical programming environments, game logic builders, and AI behavior tree editors.

The library draws everything through Dear ImGui and does not depend on a specific graphics API.

## Key Features

- **Unchanged Dear ImGui**: This project does not depend on modifications to Dear ImGui.

- **Zoom**: Zoom functionality enables detailed viewing and efficient navigation. The font system ensures precise text rendering at various zoom levels.
<div align="center">
    <img src="https://github.com/Azzinoth/VisualNodeSystem/blob/media/Zoom.gif" width="60%">
</div>

- **Reroute Nodes**: Reroute nodes offer enhanced organization for clearer, more readable visual graphs, enabling flexible customization of connection paths. They also simplify debugging by making connections traceable. To add a reroute node, just double-click on a connection.
<div align="center">
    <img src="https://github.com/Azzinoth/VisualNodeSystem/blob/media/RerouteNodes.gif" width="60%">
</div>

- **Group Comments**: Improve clarity and organization within the visual node-based interface by allowing users to encircle and highlight node collections, signifying their combined functionality.
<div align="center">
    <img src="https://github.com/Azzinoth/VisualNodeSystem/blob/media/Group Comments.png" width="100%">
</div>

- **Sub-Area Nodes**: Encapsulate part of a graph inside a single, self-contained, reusable node. A sub-area node owns its own nested node area, exposed to the parent graph through dedicated input and output boundary nodes, letting user build graphs hierarchically and keep complex logic readable. Sub-areas can be nested, and are fully copyable: duplicating one deep-copies its entire inner graph, so every copy is independent.
<div align="center">
    <img src="https://github.com/Azzinoth/VisualNodeSystem/blob/media/SubAreaNode_0.gif?raw=true" width="49%">
    <img src="https://github.com/Azzinoth/VisualNodeSystem/blob/media/SubAreaNode_1.gif?raw=true" width="49%">
</div>

- **Link Nodes**: Connect two separate node areas by reference, so several places can share and reuse the same node or graph instead of duplicating it. Think of a link node as a tunnel between two different node areas.
<div align="center">
    <img src="https://github.com/Azzinoth/VisualNodeSystem/blob/media/LinkNode.png" width="60%">
    <p><em>Text from a String Literal node is used in two node areas (graphs): it lives and is consumed in its own area (left), but it also enters a link node and comes out of its partner link node in a different area (right), where it drives other logic.</em></p>
</div>

- **Flexible Socket Management**: The library offers functionalities for managing node sockets (input/output). These sockets serve as points of data connection between different nodes.

- **JSON Serialization**: The library provides functionalities to serialize/deserialize the node data to/from JSON format.

- **Integrated Copy/Paste**: With the help of JSON serialization/deserialization, elements can be copied from one node area to the same or another node area. Besides the Ctrl+C, Ctrl+X and Ctrl+V shortcuts, a node area has `CopySelectedToClipboard`, `CutSelectedToClipboard` and `PasteFromClipboard` functions, and `CopySelectedToText`, `CutSelectedToText` and `PasteFromText` that work with the text directly and do not use the clipboard.
<div align="center">
    <img src="https://github.com/Azzinoth/VisualNodeSystem/blob/media/Copy and Paste.gif" width="60%">
</div>

- **Node Factory For Child Node Creation**: The library includes a system for creating child nodes using a node factory, which enables JSON serialization of custom nodes.

- **Custom Context Menus**: The library supports the integration of custom context menus.

- **File System Integration**: The system allows you to save/load node data to/from files.

- **Node Event Callbacks**: The library provides functionalities to set callbacks for node events.

I have personally used it in two of my projects:

[Focal Engine Test Platform](https://github.com/Azzinoth/FocalEngineTestPlatform) makes extensive use of the multi node area capabilities: test logic is split across many node areas connected with link nodes and encapsulated in sub-area nodes. The panel on the left helps to manage that structure, it shows the hierarchy of all node areas, with indicators for parent/child relationships, the presence of link nodes, and whether a window is currently open for an area, while opened areas appear as tabs above the editor.
![Focal Engine Test Platform](https://github.com/Azzinoth/VisualNodeSystem/blob/media/FocalEngineTestPlatform_Window.png)

[Focal Engine Editor](https://github.com/Azzinoth/FocalEngineEditor)
![Focal Engine Editor material window](https://github.com/Azzinoth/VisualNodeSystem/blob/media/Focal%20Engine%20Editor%20example.png)

## Examples

The [Visual Node System Example](https://github.com/Azzinoth/VisualNodeSystem-Example) shows how to use the library and has two branches:

- [`master`](https://github.com/Azzinoth/VisualNodeSystem-Example/tree/master) is the simpler one. It sets up the window with GLFW and Dear ImGui with OpenGL directly in `main.cpp`, so it shows the least code needed to use the library. It builds on Windows.
- [`multi-backend`](https://github.com/Azzinoth/VisualNodeSystem-Example/tree/multi-backend) is more complex. It is built on [FEBasicApplication](https://github.com/Azzinoth/FEBasicApplication), which handles the window, Dear ImGui and the graphics backend (OpenGL or WebGPU), and builds for Windows, MacOS, Linux and the Web. The [live demo](https://azzinoth.github.io/VisualNodeSystem-Example/) runs this branch.

## Usage

**When using this project as a Git submodule, ensure you provide the path to Dear ImGui in your project.**

To add this module to your project, use the following command:

```bash
git submodule add https://github.com/Azzinoth/VisualNodeSystem
```

If you want to move the submodule to a folder named "SubSystems", for example, use the following command:

```bash
git mv VisualNodeSystem SubSystems/
```

## Tests

The master branch has no tests, to keep it lightweight. Everything test-related (except the GitHub Actions workflows) is in the [tests branch](https://github.com/Azzinoth/VisualNodeSystem/tree/tests).

## Third Party Licenses

This project uses the following third-party libraries:

1) **GLM**: This library is licensed under a permissive open-source license, similar to the MIT license. The full license text can be found at [GLM's GitHub repository](https://github.com/g-truc/glm/blob/master/copying.txt).

2) **jsoncpp**: This library is licensed under the MIT License. The full license text can be found at [jsoncpp's GitHub repository](https://github.com/open-source-parsers/jsoncpp/blob/master/LICENSE).

3) **stduuid**: This library is licensed under the MIT License. The full license text can be found at [stduuid's GitHub repository](https://github.com/mariusbancila/stduuid/blob/master/LICENSE). It includes a bundled copy of [Microsoft GSL](https://github.com/microsoft/GSL), which is also licensed under the MIT License.
