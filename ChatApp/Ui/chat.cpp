#include <ws2tcpip.h>
#pragma comment(lib, "Ws2_32.lib")
#include "ui.h"
#include "../Dependencies/ImGui/imgui.h"

void DrawChatUi(Application& app, Ui& ui) {
	// If there is no connection let the user know that they can create one
	if (!app.ChatClient.has_value()) {
		ImGui::Text("Connect to a Remote Server");
		
		ImGui::Separator();

		ImGui::InputText("##Address", ui.szRemoteAddr, sizeof(ui.szRemoteAddr));
		
		ImGui::Text("Port");
		ImGui::SetNextItemWidth(100.0f);
		ImGui::InputInt("##port", &ui.iPort, 0);

		// clamp port to valid range
		if (ui.iPort < 0) ui.iPort = 0;
		if (ui.iPort > 65535) ui.iPort = 65535;

		ImGui::Spacing();

		if (ImGui::Button("Connect", ImVec2(120, 0))) {
			// basic validation before allowing connect
			if (strlen(ui.szRemoteAddr) != 0) {
				sockaddr_in6 addr6{};

				addr6.sin6_family = AF_INET6;
				addr6.sin6_port = htons(static_cast<uint16_t>(ui.iPort));

				if (inet_pton(AF_INET6, ui.szRemoteAddr, &addr6.sin6_addr) == 1) {
					sockaddr_storage addrStorage{};
					std::memcpy(&addrStorage, &addr6, sizeof(addr6));

					auto result = ChatClient<ChatMessage>::create_client(addrStorage);

					if (result.has_value()) {
						app.ChatClient = std::move(*result);
					}
					else {
						ui.szLastError = result.error();
					}
				}
				else {
					ui.szLastError = "Invalid remote address";
				}
			}
		}

		ImGui::SameLine();

		ImGui::Text(ui.szLastError.c_str());
	}
	// If there is a connection
	else
	{
		// Safe to dereference here since there is a check whether this has a value
		ChatClient<ChatMessage>& client = *app.ChatClient;

		if (ImGui::Button("Test")) {
			//client.send_msg_to_handler(67);
		}

		ImGui::Text(std::format("Connected to: {}", ui.szRemoteAddr).c_str());
	}
}


void DrawUserListUi(Application& app) {
	ImGuiIO& io = ImGui::GetIO();
	float sidebar_width = 250.0f;

	
}

void DrawSettingsUi(Application& app) {
	ImGui::Text("Settings");
}