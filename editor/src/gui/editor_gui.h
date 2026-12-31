#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <fika_engine.h>
#include "../data/editor_entity.h"

using namespace FikaEngine;

namespace FikaEditor
{
	class Editor;

	class EditorGUI
	{
	private:
		Editor* editor;
		bool cursorHover = false;
		bool consistentScaling = false;

		void projectPanel();
		void entitiesList();

	public:
		void init(Editor* editor);
		bool getCursorHover() { return cursorHover; }
		void entityInspector(Entity* entity);
		void displayEntityComponents(Entity& entity);
		void displayAttribute(EditorEntityAttribute& attribute);
		static std::string entityDisplayName(Entity& entity);
	};
}