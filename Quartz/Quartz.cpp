#define _CRT_SECURE_NO_WARNINGS
#include <KHR/khrplatform.h>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#define IMGUI_IMPL_OPENGL_ES3
#include "ImGui/imgui.h"
#include "ImGui/imgui_impl_glfw.h"
#include "ImGui/imgui_impl_opengl3.h"

#include "ImageLoader.h"
#include "UIHelper.h"
#include "Util.h"
#include "User.h"
#include "VideoPlayer.h"

#include <iostream>
#include <chrono>
#include <thread>
#include <vector>
#include <string>
int width = 1920;
int height = 1080;

bool leftArrowHovered = false;
bool rightArrowHovered = false;
bool leftArrowPressed = false;
bool rightArrowPressed = false;
bool autoplayButtonHovered = false;
bool autoplayButtonPressed = false;

bool showFileExplorer = true;
float fileExplorerWidth = 300.0f;

bool isDragging = false;
ImVec2 lastMousePos = ImVec2(0.0, 0.0);

#define currentImage User::currentImage

void drop_callback(GLFWwindow* window, int count, const char** paths) {
	for (int i = 0; i < count; i++) {
		if (isAcceptedFormat(paths[i])) {
			printf("Dropped file: %s\n", paths[i]);
			User::image_paths.push_back(paths[i]);
		}
	}
	User::index = User::image_paths.size() - 1;
	User::LoadIndex(User::index);
}

std::string get_file_name(std::string filepath) {
	size_t lastSlash = filepath.find_last_of("/\\");
	if (lastSlash == std::string::npos)
		return filepath;
	return filepath.substr(lastSlash + 1);
}

int main(int argc, char* argv[]) {

	std::cout << "Hello World!\n";

	

#pragma region File Identification
	// First we look at argc to see how many arguments we have
	// the first argument is always the application name

	if (argc > 1) {
		// Collect all valid image files from arguments
		for (int i = 1; i < argc; i++) {
			std::string filepath = argv[i];
			if (isAcceptedFormat(filepath.c_str())) {
				User::image_paths.push_back(filepath);
			}
		}
	}
	else {
		std::string list;
		std::vector<std::string> filepaths;
		bool hasAccepted = false;
		do {
			std::cout << "Please input a file path(s): ";
			std::getline(std::cin, list);
			std::string current_path = "";

			std::size_t prev = 0, pos;
			while ((pos = list.find_first_of('" "', prev)) != std::string::npos) {
				if (pos > prev) {
					current_path = stripQuotes(list.substr(prev, pos - prev));
					if (isAcceptedFormat(current_path.c_str())) {
						filepaths.push_back((current_path));
					}
				}
				prev = pos + 1;
			}
			if (prev < list.length()) {
				current_path = stripQuotes(list.substr(prev, std::string::npos));
				if (isAcceptedFormat(current_path.c_str())) {
					filepaths.push_back(current_path);
				}
			}
			

		} while (hasAccepted);

		User::image_paths = filepaths;
	}

	if (User::image_paths.empty()) {
		std::cout << "No supported image files provided\n";
		return 0;
	}

	std::cout << "Found " << User::image_paths.size() << " supported image file(s)\n";

#pragma endregion


#pragma region Library Stuff
	// == Initialize GLFW ==
	if (!glfwInit()) {
		std::cout << "Glfw initialization failed\n";
		return -1;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	GLFWwindow* window = glfwCreateWindow(1920, 1080, "Quartz: Media Player", nullptr, nullptr);
	if (!window) {
		std::cout << "Window creation failed\n";
		return -1;
	}
	glfwMakeContextCurrent(window);
	glfwSwapInterval(1);
	glfwMaximizeWindow(window);
	glfwSetDropCallback(window, drop_callback);

	// == Initialize GLAD ==
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
		std::cout << "Glad initialization failed\n";
		return -1;
	}
	std::cout << "Glad initialized\n";

	// == OpenGL config ==
	glEnable(GL_CULL_FACE);
	glCullFace(GL_BACK);
	glFrontFace(GL_CCW);
	glEnable(GL_DEPTH_TEST);
	glViewport(0, 0, width, height);

	// == ImGui init ==
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO(); (void)io;
	ImGui::StyleColorsDark();
	ImGui::GetStyle().Colors[ImGuiCol_WindowBg].w = 1.0f;
	

	ImGuiStyle& style = ImGui::GetStyle();
	style.WindowRounding = 5.0f;
	style.WindowBorderSize = 1.0f;
	style.WindowPadding = ImVec2(15, 15);
	style.FramePadding = ImVec2(8, 6);
	style.ItemSpacing = ImVec2(12, 8);
	style.ItemInnerSpacing = ImVec2(8, 6);
	style.IndentSpacing = 25.0f;
	style.ScrollbarSize = 15.0f;
	style.GrabMinSize = 10.0f;
	style.ChildRounding = 5.0f;
	style.FrameRounding = 3.0f;

	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init("#version 330");
	io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 18.0f);
	ImGui_ImplOpenGL3_CreateFontsTexture();
	io.IniFilename = NULL;
#pragma endregion

	glfwMakeContextCurrent(window);
	User::LoadIndex(User::index);
	
	currentImage = ImageLoader::GetImage();

	if (!currentImage->loaded) {
		std::cout << "Failed to load first image file\n";
		return 1;
	}

	using clock = std::chrono::high_resolution_clock;
	auto lastFrame = clock::now();
	bool gpu_checked = false;
	while (!glfwWindowShouldClose(window)) {
		glfwPollEvents();

		float deltaTime = io.DeltaTime;

		
		if (currentImage->isGif) {
			currentImage->frameTimer += deltaTime;
			if (currentImage->frameTimer >= currentImage->frames[currentImage->currentFrameIndex].delay / 1000.0f) {
				currentImage->frameTimer = 0.0f;
				currentImage->currentFrameIndex = (currentImage->currentFrameIndex + 1) % currentImage->frames.size();
			}
		}

		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();

		ImVec2 window_size = ImGui::GetIO().DisplaySize;

		

		ImGui::SetNextWindowPos(ImVec2(0, 0));
		ImGui::SetNextWindowSize(window_size);
		ImGui::Begin("Quartz: Media Player", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoScrollbar);

		

		if (currentImage->loaded) {
			ImVec2 windowSize = ImGui::GetContentRegionAvail();
			ImVec2 windowPos = ImGui::GetCursorScreenPos();

			if (currentImage->isVideo) {
				if (ImageLoader::vidPlayer.DecodeNextFrame()) {
					GLint prevTex;
					glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex);

					glBindTexture(GL_TEXTURE_2D, currentImage->textureID);
					
					glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
					glPixelStorei(GL_UNPACK_ROW_LENGTH,
						ImageLoader::vidPlayer.rgbaFrame->linesize[0] / 4);

					glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0,
						currentImage->width, currentImage->height,
						GL_RGBA, GL_UNSIGNED_BYTE,
						ImageLoader::vidPlayer.GetFrameData());

					glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
					glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

					glBindTexture(GL_TEXTURE_2D, prevTex);

				}
				
				if (not gpu_checked) {
					gpu_checked = true;

					std::vector<uint8_t> gpuPixels(1920 * 1080 * 4);

					GLint prevTex;
					glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex);

					glBindTexture(GL_TEXTURE_2D, currentImage->textureID);

					glPixelStorei(GL_PACK_ALIGNMENT, 1);
					glPixelStorei(GL_PACK_ROW_LENGTH, 0);

					glGetTexImage(
						GL_TEXTURE_2D,
						0,
						GL_RGBA,
						GL_UNSIGNED_BYTE,
						gpuPixels.data()
					);

					glBindTexture(GL_TEXTURE_2D, prevTex);

					for (int i = 0; i < 10; ++i) {
						std::cout << "GPU "
							<< (int)gpuPixels[i * 4 + 0] << " "
							<< (int)gpuPixels[i * 4 + 1] << " "
							<< (int)gpuPixels[i * 4 + 2] << " "
							<< (int)gpuPixels[i * 4 + 3] << "\n";
					}
				}
			}

			ImGui::SetCursorPos(ImVec2((window_size.x - 1280) * 0.5f, 10));
			if (ImGui::InputText("##FilePath", User::file_input, sizeof(User::file_input),
				ImGuiInputTextFlags_EnterReturnsTrue)) {
				std::string newPath(User::file_input);
				newPath = stripQuotes(newPath);

				if (isAcceptedFormat(newPath.c_str())) {
					auto it = std::find(User::image_paths.begin(), User::image_paths.end(), newPath);
					if (it != User::image_paths.end()) {
						User::index = std::distance(User::image_paths.begin(), it);
					}
					else {
						User::image_paths.push_back(newPath);
						User::index = User::image_paths.size() - 1;
					}

					User::LoadIndex(User::index);
				}
				else {
					std::cout << "Unsupported file format: " << newPath << std::endl;
				}

				strncpy(User::file_input, User::image_paths[User::index].c_str(), sizeof(User::file_input));
				User::file_input[sizeof(User::file_input) - 1] = '\0';
			}

			bool textBoxActive = ImGui::IsItemActive();

			const float arrowSize = 40.0f;
			const float arrowOffset = 50.0f;
			const float backgroundRadius = 35.0f;

			ImVec2 leftArrowCenter = ImVec2(windowPos.x + arrowOffset, windowPos.y + windowSize.y * 0.5f);
			ImVec2 rightArrowCenter = ImVec2(windowPos.x + windowSize.x - arrowOffset, windowPos.y + windowSize.y * 0.5f);

			ImVec2 autoplayButtonCenter = ImVec2(windowPos.x + windowSize.x * 0.5f, windowPos.y + arrowOffset);

			float windowAspect = windowSize.x / windowSize.y;
			float imageAspect = 0.0;
			//if (User::vid_player.CheckIsOpen()) {
			//	imageAspect = (float)User::vid_player.GetWidth() / (float)User::vid_player.GetHeight();
			//}
			//else {
				imageAspect = (float)currentImage->width / (float)currentImage->height;
			//}

			ImVec2 baseImageSize;
			if (imageAspect > windowAspect) {
				baseImageSize.x = windowSize.x;
				baseImageSize.y = windowSize.x / imageAspect;
			}
			else {
				baseImageSize.y = windowSize.y;
				baseImageSize.x = windowSize.y * imageAspect;
			}

			ImVec2 scaledImageSize = ImVec2(baseImageSize.x * User::zoom, baseImageSize.y * User::zoom);

			ImGuiIO& io = ImGui::GetIO();
			ImVec2 mousePos = io.MousePos;

			bool mouseOverImage = mousePos.x >= windowPos.x && mousePos.x <= windowPos.x + windowSize.x && mousePos.y >= windowPos.y && mousePos.y <= windowPos.y + windowSize.y;

			bool prevLeftArrowHovered = leftArrowHovered;
			bool prevRightArrowHovered = rightArrowHovered;

			leftArrowHovered = false;
			rightArrowHovered = false;

			if (User::image_paths.size() > 1) {
				if (User::index > 0) {
					leftArrowHovered = isPointInArrowArea(mousePos, leftArrowCenter, arrowSize);
					if (leftArrowHovered) mouseOverImage = false;
				}
				if (User::index < User::image_paths.size() - 1) {
					rightArrowHovered = isPointInArrowArea(mousePos, rightArrowCenter, arrowSize);
					if (rightArrowHovered) mouseOverImage = false;
				}
				
				autoplayButtonHovered = isPointInArrowArea(mousePos, autoplayButtonCenter, arrowSize);
				if (autoplayButtonHovered) mouseOverImage = false;
			}

			if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
				if (leftArrowHovered && User::index > 0) {
					leftArrowPressed = true;
				}
				if (rightArrowHovered && User::index < User::image_paths.size() - 1) {
					rightArrowPressed = true;
				}
				if (autoplayButtonHovered && User::image_paths.size() > 1) {
					autoplayButtonPressed = true;
				}
			}

			if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
				if (leftArrowPressed && leftArrowHovered && User::index > 0) {
					User::index--;
					User::LoadIndex(User::index);
				}
				if (rightArrowPressed && rightArrowHovered && User::index < User::image_paths.size() - 1) {
					User::index++;
					User::LoadIndex(User::index);
				}
				leftArrowPressed = false;
				rightArrowPressed = false;
			}

			if (User::image_paths.size() > 1) {
				if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow) && User::index > 0) {
					User::index--;
					User::LoadIndex(User::index);
				}
				if (ImGui::IsKeyPressed(ImGuiKey_RightArrow) && User::index < User::image_paths.size() - 1) {
					User::index++;
					User::LoadIndex(User::index);
				}
			}

			if (mouseOverImage) {
				static float targetZoom = 1.0f;
				static bool isZooming = false;

				if (io.MouseWheel != 0.0f) {
					float zoomSpeed = 0.15f;
					targetZoom *= powf(2.0f, io.MouseWheel * zoomSpeed);
					if (targetZoom < 0.1f) targetZoom = 0.1f;
					if (targetZoom > 10.0f) targetZoom = 10.0f;
					isZooming = true;
				}

				if (isZooming) {
					float lerpSpeed = 8.0f;
					float oldZoom = User::zoom;
					User::zoom += (targetZoom - User::zoom) * lerpSpeed * io.DeltaTime;

					if (fabsf(targetZoom - User::zoom) < 0.01f) {
						User::zoom = targetZoom;
						isZooming = false;
					}

					if (User::zoom != oldZoom) {
						ImVec2 mouseRelativeToWindow = ImVec2(mousePos.x - windowPos.x, mousePos.y - windowPos.y);
						ImVec2 imageCenter = ImVec2(windowSize.x * 0.5f + User::panOffset.x, windowSize.y * 0.5f + User::panOffset.y);
						ImVec2 mouseRelativeToImage = ImVec2(mouseRelativeToWindow.x - imageCenter.x, mouseRelativeToWindow.y - imageCenter.y);

						float zoomRatio = User::zoom / oldZoom;
						User::panOffset.x -= mouseRelativeToImage.x * (zoomRatio - 1.0f);
						User::panOffset.y -= mouseRelativeToImage.y * (zoomRatio - 1.0f);
					}
				}

				if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
					isDragging = true;
					lastMousePos = mousePos;
				}
			}

			if (!textBoxActive && isDragging) {
				if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
					ImVec2 mouseDelta = ImVec2(mousePos.x - lastMousePos.x, mousePos.y - lastMousePos.y);
					User::panOffset.x += mouseDelta.x;
					User::panOffset.y += mouseDelta.y;
					lastMousePos = mousePos;
				}
				else {
					isDragging = false;
				}
			}

			

			if (mouseOverImage && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
				User::zoom = 1.0f;
				User::panOffset = glm::vec2(0.0f, 0.0f);
			}

			ImVec2 imagePos;
			imagePos.x = windowPos.x + (windowSize.x - scaledImageSize.x) * 0.5f + User::panOffset.x;
			imagePos.y = windowPos.y + (windowSize.y - scaledImageSize.y) * 0.5f + User::panOffset.y;

			ImGui::BeginChild("ImageView", ImVec2(windowSize.x, windowSize.y - 10), false, ImGuiWindowFlags_NoScrollbar);

			ImGui::SetCursorScreenPos(imagePos);

			GLuint textureToDraw = 0;

			//if (User::vid_player.CheckIsOpen()) {
			//	User::vid_player.Update(deltaTime);
			//	textureToDraw = User::vid_player.GetTextureID();
			//}
			//else {
				textureToDraw = currentImage->isGif ?
					currentImage->frames[currentImage->currentFrameIndex].textureID :
					currentImage->textureID;
			//}

			ImGui::Image((ImTextureID)(intptr_t)textureToDraw, scaledImageSize);

			ImGui::EndChild();

			ImDrawList* drawList = ImGui::GetWindowDrawList();

			if (User::image_paths.size() > 1) {
				if (User::index > 0) {
					ImU32 bgColor, arrowColor;
					float alpha = leftArrowHovered ? 0.9f : 0.6f;

					if (leftArrowPressed && leftArrowHovered) {
						bgColor = IM_COL32(80, 80, 80, (int)(255 * alpha));
						arrowColor = IM_COL32(220, 220, 220, 255);
					}
					else if (leftArrowHovered) {
						bgColor = IM_COL32(60, 60, 60, (int)(255 * alpha));
						arrowColor = IM_COL32(255, 255, 255, 255);
					}
					else {
						bgColor = IM_COL32(40, 40, 40, (int)(255 * alpha));
						arrowColor = IM_COL32(200, 200, 200, 255);
					}

					drawList->AddCircleFilled(leftArrowCenter, backgroundRadius, bgColor);
					drawList->AddCircle(leftArrowCenter, backgroundRadius, IM_COL32(100, 100, 100, (int)(255 * alpha)), 0, 2.0f);

					drawArrow(drawList, leftArrowCenter, arrowSize, true, arrowColor);
				}

				if (User::index < User::image_paths.size() - 1) {
					ImU32 bgColor, arrowColor;
					float alpha = rightArrowHovered ? 0.9f : 0.6f;

					if (rightArrowPressed && rightArrowHovered) {
						bgColor = IM_COL32(80, 80, 80, (int)(255 * alpha));
						arrowColor = IM_COL32(220, 220, 220, 255);
					}
					else if (rightArrowHovered) {
						bgColor = IM_COL32(60, 60, 60, (int)(255 * alpha));
						arrowColor = IM_COL32(255, 255, 255, 255);
					}
					else {
						bgColor = IM_COL32(40, 40, 40, (int)(255 * alpha));
						arrowColor = IM_COL32(200, 200, 200, 255);
					}

					drawList->AddCircleFilled(rightArrowCenter, backgroundRadius, bgColor);
					drawList->AddCircle(rightArrowCenter, backgroundRadius, IM_COL32(100, 100, 100, (int)(255 * alpha)), 0, 2.0f);

					drawArrow(drawList, rightArrowCenter, arrowSize, false, arrowColor);
				}

				ImU32 bgColor, iconColor;
				float alpha = autoplayButtonHovered ? 0.9f : 0.6f;
			}

			ImGui::Text("Mouse wheel: Zoom");
			ImGui::SetCursorPos(ImVec2(10, windowSize.y - 20));
			ImGui::Text("Left drag: Pan");
			ImGui::SetCursorPos(ImVec2(10, windowSize.y - 0));
			ImGui::Text("Double-click: Reset view");
		}


		ImGui::End();
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		ImGui::Render();
		int display_w, display_h;
		glfwGetFramebufferSize(window, &display_w, &display_h);
		glViewport(0, 0, display_w, display_h);
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

		glfwSwapBuffers(window);
	}

	ImageLoader::vidPlayer.Close();

	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();
	glfwDestroyWindow(window);
	glfwTerminate();
	std::cout << "Goodbye world!\n";
	return 0;
}