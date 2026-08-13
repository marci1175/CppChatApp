#include "ui.h"
#include "../Dependencies/ImGui/imgui.h"

void DrawChatUi(Application& app) {
	ImGui::Text("Hello World!");

	if (ImGui::Button(std::format("Counter: {}", app.counter).c_str())) {
		app.counter++;
	}
}