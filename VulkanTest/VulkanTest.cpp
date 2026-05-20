#include "VulkanTest.hpp"
#include "algorithm"
#include <chrono>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "glm/gtc/matrix_transform.hpp"
#include <fstream>

test::test() : w_info{ 1280, 1080, "Vulkan" }, window(nullptr)
{
	
}

test::test(windowInfo window_info) : w_info(window_info), window(nullptr)
{
	initWindow();
	initVulkan();
}

void test::initVulkan()
{
	createInstance();
	setupMessenger();
	createSurface();
	pickupPhysicalDevice();
	createLogicDevice();
	createSwapChain();
	createImageView();
	createRenderPass();
	createDescriptorSetLayout();
	createGraphicsPipeline();
	createDepthResources();
	createFrameBuffers();
	createCommandPool();
	createTextureImage();
	createTextureImageView();
	createTextureSampler();
	createVertexBuffer();
	createIndexBuffer();
	createUBOBuffers();
	createDescriptorPool();
	createDescriptorSets();
	createCommandBuffer();
	createSyncObjects();
}

void test::pickupPhysicalDevice()
{
	uint32_t deviceCount;
	vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
	if (deviceCount == 0)
	{
		throw std::runtime_error("Failed to enumerate physical devices!");
	}
	std::vector<VkPhysicalDevice> devices(deviceCount);
	vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());

	for (const auto& physicalDevice : devices)
	{
		if (isDeviceSuitable(physicalDevice))
		{
			device = physicalDevice;
			break;
		}
	}
	if (device == nullptr)
	{
		throw std::runtime_error("None of Devices is suitable!");
	}
}

void test::createSurface()
{
	if (glfwCreateWindowSurface(instance, window, nullptr, &surface) != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create Surface_KHR");
	}
}

queueFamily test::findQueueFamilyIndex(VkPhysicalDevice c_device)
{
	uint32_t queueFamiliesCount;
	vkGetPhysicalDeviceQueueFamilyProperties(c_device, &queueFamiliesCount, nullptr);
	std::vector<VkQueueFamilyProperties> queueFamilies(queueFamiliesCount);
	vkGetPhysicalDeviceQueueFamilyProperties(c_device, &queueFamiliesCount, queueFamilies.data());

	int index = 0;
	queueFamily foundQueueFamily;
	for (const auto& QF : queueFamilies)
	{
		if (QF.queueFlags & VK_QUEUE_GRAPHICS_BIT)
		{
			foundQueueFamily.graphicsQueueFamily = index;
		}

		VkBool32 presentSupported = false;
		vkGetPhysicalDeviceSurfaceSupportKHR(c_device, index, surface, &presentSupported);
		if (presentSupported)
		{
			foundQueueFamily.presentQueueFamily = index;
		}
		if (foundQueueFamily.isComplete()) {
			break;
		}
		index++;
	}

	return foundQueueFamily;
}

void test::createLogicDevice()
{
	std::set<uint32_t> indices = { q_Family.graphicsQueueFamily.value(), q_Family.presentQueueFamily.value()};
	float queuePriorities = 1.f;
	std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
	for (uint32_t index : indices)
	{
		
		VkDeviceQueueCreateInfo queueCreateInfo{};
		queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		queueCreateInfo.queueFamilyIndex = index;
		queueCreateInfo.queueCount = 1;
		queueCreateInfo.pQueuePriorities = &queuePriorities;
		queueCreateInfos.push_back(queueCreateInfo);
	}
	VkPhysicalDeviceFeatures features{};
	features.samplerAnisotropy = VK_TRUE;
	VkDeviceCreateInfo createInfo{};
	createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
	createInfo.pQueueCreateInfos = queueCreateInfos.data();
	createInfo.pEnabledFeatures = &features;
	createInfo.ppEnabledExtensionNames = deviceExtensions.data();
	createInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());

	if (vkCreateDevice(device, &createInfo, nullptr, &logicDevice) != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create logic device");
	}
	vkGetDeviceQueue(logicDevice, q_Family.graphicsQueueFamily.value(), 0, &graphicsQueue);
	vkGetDeviceQueue(logicDevice, q_Family.presentQueueFamily.value(), 0, &presentQueue);
}

bool test::isDeviceSuitable(VkPhysicalDevice c_device)
{
	VkPhysicalDeviceProperties deviceProperties;
	VkPhysicalDeviceFeatures deviceFeatures;
	vkGetPhysicalDeviceProperties(c_device, &deviceProperties);
	vkGetPhysicalDeviceFeatures(c_device, &deviceFeatures);
	//std::cout << deviceProperties.deviceName << std::endl;
	q_Family = findQueueFamilyIndex(c_device);
	bool deviceExtensionSupported = checkDeviceExtensionSupported(c_device);
	bool SwapChainAdequate = false;
	if (deviceExtensionSupported)
	{
		SwapChainDetails detail = querySwapChainSupport(c_device);
		SwapChainAdequate = !detail.formats.empty() && !detail.modes.empty();
	}
	return deviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU  &&
		deviceFeatures.geometryShader && q_Family.isComplete() && deviceExtensionSupported
		&& SwapChainAdequate;
}

bool test::checkDeviceExtensionSupported(VkPhysicalDevice c_device)
{
	uint32_t deviceExtensionCount;
	vkEnumerateDeviceExtensionProperties(c_device, nullptr, &deviceExtensionCount, nullptr);
	std::vector<VkExtensionProperties> deviceExtensionsP(deviceExtensionCount);
	vkEnumerateDeviceExtensionProperties(c_device, nullptr, &deviceExtensionCount, deviceExtensionsP.data());

	std::set<std::string> requiredExtensions(deviceExtensions.begin(), deviceExtensions.end());
	for (const auto& Extension : deviceExtensionsP)
	{
		requiredExtensions.erase(Extension.extensionName);
	}

	return requiredExtensions.empty();
}

void test::destroyDebugUtilsMessenger(VkInstance c_instance, VkDebugUtilsMessengerEXT c_debugMessenger, VkAllocationCallbacks* c_allocation)
{
	auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(c_instance, "vkDestroyDebugUtilsMessengerEXT");
	if (func != nullptr)
		func(c_instance, c_debugMessenger, c_allocation);
}

SwapChainDetails test::querySwapChainSupport(VkPhysicalDevice c_device)
{
	SwapChainDetails details;
	details.cap = GetSurfaceCap(c_device);
	details.formats = GetSurfaceFmt(c_device);
	details.modes = GetSurfacePM(c_device);

	return details;
}

VkSurfaceCapabilitiesKHR test::GetSurfaceCap(VkPhysicalDevice c_device)
{
	VkSurfaceCapabilitiesKHR SurCap;
	vkGetPhysicalDeviceSurfaceCapabilitiesKHR(c_device, surface, &SurCap);
	return SurCap;
}

std::vector<VkSurfaceFormatKHR> test::GetSurfaceFmt(VkPhysicalDevice c_device)
{
	uint32_t FmtCount;
	vkGetPhysicalDeviceSurfaceFormatsKHR(c_device, surface, &FmtCount, nullptr);

	std::vector<VkSurfaceFormatKHR> SurFmt(FmtCount);  // ✅ 分配空间
	if (FmtCount != 0)
	{
		vkGetPhysicalDeviceSurfaceFormatsKHR(c_device, surface, &FmtCount, SurFmt.data());
	}
	return SurFmt;
}

std::vector<VkPresentModeKHR> test::GetSurfacePM(VkPhysicalDevice c_device)
{
	uint32_t PModeCount;
	vkGetPhysicalDeviceSurfacePresentModesKHR(c_device, surface, &PModeCount, nullptr);

	std::vector<VkPresentModeKHR> PModes(PModeCount);  // ✅ 分配空间
	if (PModeCount != 0)
	{
		vkGetPhysicalDeviceSurfacePresentModesKHR(c_device, surface, &PModeCount, PModes.data());
	}
	return PModes;
}

VkSurfaceFormatKHR test::chooseSurfaceFmt(const SwapChainDetails& details)
{
	const std::vector<VkSurfaceFormatKHR>& availableFormats = details.formats;
	for (const auto& availableFormat : availableFormats)
	{
		if (availableFormat.format == VK_FORMAT_B8G8R8A8_SRGB && availableFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
		{
			return availableFormat;
		}
	}

	return availableFormats[0];
}

VkPresentModeKHR test::choosePresentMode(const SwapChainDetails& details)
{
	const std::vector<VkPresentModeKHR>& availablePresentModes = details.modes;
	for (const auto& availablePresentMode : availablePresentModes)
	{
		if (availablePresentMode == VK_PRESENT_MODE_MAILBOX_KHR)
		{
			return availablePresentMode;
		}
	}
	return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D test::chooseExtent2D(const SwapChainDetails& details)
{
	const VkSurfaceCapabilitiesKHR& capabilities = details.cap;
	if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
	{
		return capabilities.currentExtent;
	}
	else {
		int width, height;
		glfwGetFramebufferSize(window, &width, &height);

		VkExtent2D actualExtent =
		{
			static_cast<uint32_t>(width),
			static_cast<uint32_t>(height)
		};

		actualExtent.width = std::clamp(actualExtent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
		actualExtent.height = std::clamp(actualExtent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
	
		return actualExtent;
	}
	return VkExtent2D();
}

void test::createSwapChain()
{
	SwapChainDetails details = querySwapChainSupport(device);

	VkSurfaceFormatKHR surfaceFormat = chooseSurfaceFmt(details);
	VkPresentModeKHR presentMode = choosePresentMode(details);
	VkExtent2D extent = chooseExtent2D(details);

	uint32_t imageCount = details.cap.minImageCount + 1;
	if (details.cap.maxImageCount > 0 && imageCount > details.cap.maxImageCount)
	{
		imageCount = details.cap.maxImageCount;
	}

	VkSwapchainCreateInfoKHR createInfo{};
	createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	createInfo.surface = surface;
	createInfo.minImageCount = imageCount;
	createInfo.imageFormat = surfaceFormat.format;
	createInfo.imageColorSpace = surfaceFormat.colorSpace;
	createInfo.imageExtent = extent;
	createInfo.imageArrayLayers = 1;
	createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

	queueFamily q_F = findQueueFamilyIndex(device);
	uint32_t queueFamilyIndices[] = { q_F.graphicsQueueFamily.value(), q_F.presentQueueFamily.value() };
	if (q_F.graphicsQueueFamily != q_F.presentQueueFamily)
	{
		createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
		createInfo.queueFamilyIndexCount = 2;
		createInfo.pQueueFamilyIndices = queueFamilyIndices;
	}
	else
	{
		createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
		createInfo.queueFamilyIndexCount = 0;
		createInfo.pQueueFamilyIndices = nullptr;
	}

	createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	createInfo.preTransform = details.cap.currentTransform;
	createInfo.clipped = VK_TRUE;
	createInfo.oldSwapchain = VK_NULL_HANDLE;

	if (vkCreateSwapchainKHR(logicDevice, &createInfo, nullptr, &swapChain) != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create swap chain!");
	}

	swapChainImageFormat = surfaceFormat.format;
	swapChainImageExtent = extent;

	GetSwapChainImages(swapChainImages);
}

void test::recreateSwapChain()
{
	int width = 0, height = 0;
	glfwGetFramebufferSize(window, &width, &height);
	while (width == 0 || height == 0)
	{
		glfwGetFramebufferSize(window, &width, &height);
		glfwWaitEvents();
	}

	vkDeviceWaitIdle(logicDevice);

	for (auto framebuffer : swapChainFrameBuffers)
	{
		vkDestroyFramebuffer(logicDevice, framebuffer, nullptr);
	}

	for (auto imageView : imageViews)
	{
		vkDestroyImageView(logicDevice, imageView, nullptr);
	}

	vkDestroySwapchainKHR(logicDevice, swapChain, nullptr);

	createSwapChain();
	createImageView();
	createDepthResources();
	createFrameBuffers();
}

void test::GetSwapChainImages(std::vector<VkImage>& images)
{
	uint32_t imageCount;
	vkGetSwapchainImagesKHR(logicDevice, swapChain, &imageCount, nullptr);
	if (imageCount != 0)
	{
		images.resize(imageCount);
		vkGetSwapchainImagesKHR(logicDevice, swapChain, &imageCount, images.data());
	}
}

void test::createImageView()
{
	GetSwapChainImages(swapChainImages);

	imageViews.resize(swapChainImages.size());
	for (int index = 0; index < imageViews.size(); index++)
	{
		imageViews[index] = createImageView(swapChainImages[index], VK_FORMAT_B8G8R8A8_SRGB);
	}
}

void test::createRenderPass()
{
	VkAttachmentDescription colorAttachmentDescription{};
	colorAttachmentDescription.flags = 0;
	colorAttachmentDescription.format = swapChainImageFormat;
	colorAttachmentDescription.samples = VK_SAMPLE_COUNT_1_BIT;
	colorAttachmentDescription.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	colorAttachmentDescription.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	colorAttachmentDescription.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	colorAttachmentDescription.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	colorAttachmentDescription.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	colorAttachmentDescription.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

	VkAttachmentDescription depthAttachmentDescription{};
	depthAttachmentDescription.flags = 0;
	depthAttachmentDescription.format = findDepthFormat();
	depthAttachmentDescription.samples = VK_SAMPLE_COUNT_1_BIT;
	depthAttachmentDescription.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	depthAttachmentDescription.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	depthAttachmentDescription.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	depthAttachmentDescription.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	depthAttachmentDescription.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	depthAttachmentDescription.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

	VkAttachmentReference colorAttachmentRef{};
	colorAttachmentRef.attachment = 0;
	colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

	VkAttachmentReference depthAttachmentRef{};
	depthAttachmentRef.attachment = 1;
	depthAttachmentRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

	VkSubpassDescription subpassDescription{};
	subpassDescription.flags = 0;
	subpassDescription.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
	subpassDescription.colorAttachmentCount = 1;
	subpassDescription.pColorAttachments = &colorAttachmentRef;
	subpassDescription.pDepthStencilAttachment = &depthAttachmentRef;

	VkSubpassDependency subpassDependency{};
	subpassDependency.srcSubpass = VK_SUBPASS_EXTERNAL;
	subpassDependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
	subpassDependency.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
	subpassDependency.dstSubpass = 0;
	subpassDependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
	subpassDependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

	std::array<VkAttachmentDescription, 2> attachments = {
		colorAttachmentDescription,
		depthAttachmentDescription
	};

	VkRenderPassCreateInfo createInfo{};
	createInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
	createInfo.attachmentCount = attachments.size();
	createInfo.pAttachments = attachments.data();
	createInfo.subpassCount = 1;
	createInfo.pSubpasses = &subpassDescription;
	createInfo.dependencyCount = 1;
	createInfo.pDependencies = &subpassDependency;

	if (vkCreateRenderPass(logicDevice, &createInfo, nullptr, &renderPass) != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create render pass!");
	}
}

void test::createFrameBuffers()
{
	swapChainFrameBuffers.resize(imageViews.size());

	for (int index = 0; index < imageViews.size(); index++)
	{
		std::array<VkImageView, 2> attachments = {
			imageViews[index],
			depthImageView
		};

		VkFramebufferCreateInfo createInfo{};
		createInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
		createInfo.attachmentCount = attachments.size();
		createInfo.pAttachments = attachments.data();
		createInfo.width = swapChainImageExtent.width;
		createInfo.height = swapChainImageExtent.height;
		createInfo.layers = 1;
		createInfo.renderPass = renderPass;

		if (vkCreateFramebuffer(logicDevice, &createInfo, nullptr, &swapChainFrameBuffers[index]) != VK_SUCCESS)
		{
			throw std::runtime_error("Failed to create frame buffers!");
		}
	}
}

void test::createCommandPool()
{
	VkCommandPoolCreateInfo poolInfo{};
	poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
	poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
	poolInfo.queueFamilyIndex = q_Family.graphicsQueueFamily.value();

	if (vkCreateCommandPool(logicDevice, &poolInfo, nullptr, &commandPool) != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create command pool!");
	}
}

void test::createCommandBuffer()
{
	commandBuffer.resize(MAX_FRAME);

	VkCommandBufferAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	allocInfo.commandBufferCount = 1;
	allocInfo.commandPool = commandPool;

	for (uint32_t index = 0; index < MAX_FRAME; index++)
	{
		if (vkAllocateCommandBuffers(logicDevice, &allocInfo, &commandBuffer[index]) != VK_SUCCESS)
		{
			throw std::runtime_error("Failed to allocate command buffers!");
		}
	}
}

void test::beginCommandBuffer(VkCommandBuffer& readyCommandBuffer, VkCommandBufferUsageFlags flags, bool isCreated)
{
	if (isCreated)
	{
		VkCommandBufferAllocateInfo allocInfo{};
		allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		allocInfo.commandBufferCount = 1;
		allocInfo.commandPool = commandPool;
		allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;

		if (vkAllocateCommandBuffers(logicDevice, &allocInfo, &readyCommandBuffer) != VK_SUCCESS)
		{
			throw std::runtime_error("Counldn't begin command buffer!");
		}
	}
	
	VkCommandBufferBeginInfo beginInfo{};
	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	beginInfo.flags = flags;
	beginInfo.pInheritanceInfo = nullptr;

	if (vkBeginCommandBuffer(readyCommandBuffer, &beginInfo) != VK_SUCCESS)
	{
		throw std::runtime_error("Counldn't begin command buffer!");
	}
}

void test::endCommandBuffer(VkCommandBuffer& readyCommandBuffer, bool isSubmited)
{
	if (vkEndCommandBuffer(readyCommandBuffer) != VK_SUCCESS)
	{
		throw std::runtime_error("Counldn't end command buffer!");
	}

	if (isSubmited)
	{
		VkSubmitInfo submitInfo{};
		submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
		submitInfo.commandBufferCount = 1;
		submitInfo.pCommandBuffers = &readyCommandBuffer;

		if (vkQueueSubmit(graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE) != VK_SUCCESS)
		{
			throw std::runtime_error("Failed to submit");
		}

		vkDeviceWaitIdle(logicDevice);

		vkFreeCommandBuffers(logicDevice, commandPool, 1, &readyCommandBuffer);
	}
}

void test::recordCommandBuffer(VkCommandBuffer recordCommandBuffer, uint32_t imageIndex, uint32_t currentFrame)
{
	beginCommandBuffer(recordCommandBuffer, 0, false);
	std::array<VkClearValue, 2> clearValues{};
	clearValues[0] = {{{0.f, 0.f, 0.f, 1.f}}};
	clearValues[1].depthStencil = { 1.f, 0 };
	VkRenderPassBeginInfo passBeginInfo{};
	passBeginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
	passBeginInfo.framebuffer = swapChainFrameBuffers[imageIndex];
	passBeginInfo.clearValueCount = clearValues.size();
	passBeginInfo.pClearValues = clearValues.data();
	passBeginInfo.renderArea.offset = { 0, 0 };
	passBeginInfo.renderArea.extent = swapChainImageExtent;
	passBeginInfo.renderPass = renderPass;

	vkCmdBeginRenderPass(recordCommandBuffer, &passBeginInfo, VK_SUBPASS_CONTENTS_INLINE);
	vkCmdBindPipeline(recordCommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, graphicsPipeline);

	VkBuffer vertexBuffers[] = { VertexBuffer };
	VkDeviceSize offsets[] = { 0 };
	vkCmdBindVertexBuffers(recordCommandBuffer, 0, 1, vertexBuffers, offsets);

	vkCmdBindIndexBuffer(recordCommandBuffer, IndexBuffer, 0, VK_INDEX_TYPE_UINT32);

	vkCmdBindDescriptorSets(recordCommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &descriptorSets[currentFrame], 0, nullptr);

	VkViewport viewport{};
	viewport.x = 0.f;
	viewport.y = 0.f;
	viewport.width = (float)swapChainImageExtent.width;
	viewport.height = (float)swapChainImageExtent.height;
	viewport.minDepth = 0.f;
	viewport.maxDepth = 1.f;
	vkCmdSetViewport(recordCommandBuffer, 0, 1, &viewport);

	VkRect2D scissor{};
	scissor.offset = { 0, 0 };
	scissor.extent = swapChainImageExtent;
	vkCmdSetScissor(recordCommandBuffer, 0, 1, &scissor);

	vkCmdDrawIndexed(recordCommandBuffer, indices.size(), 1, 0, 0, 0);
	vkCmdEndRenderPass(recordCommandBuffer);
	endCommandBuffer(recordCommandBuffer, false);
}

void test::drawFrame()
{
	static uint32_t currentFrame = 0;
	vkWaitForFences(logicDevice, 1, &inFlightFence[currentFrame], VK_TRUE, UINT64_MAX);

	uint32_t imageIndex;
	VkResult results = vkAcquireNextImageKHR(logicDevice, swapChain, UINT64_MAX, imageAvailableSemaphore[currentFrame], nullptr, &imageIndex);

	if (results == VK_ERROR_OUT_OF_DATE_KHR || results == VK_SUBOPTIMAL_KHR)
	{
		recreateSwapChain();
		return;
	}
	else if (results != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to acquired images!");
	}

	vkResetFences(logicDevice, 1, &inFlightFence[currentFrame]);

	vkResetCommandBuffer(commandBuffer[currentFrame], 0);
	recordCommandBuffer(commandBuffer[currentFrame], imageIndex, currentFrame);
	updateUBOBuffer(currentFrame);

	// 根据获取到的图像索引选择对应的 renderFinished 信号量
	VkSemaphore currentRenderFinishedSemaphore = renderFinishedSemaphores[imageIndex];

	VkSemaphore waitSemaphores[] = { imageAvailableSemaphore[currentFrame] };
	VkSemaphore signalSemaphores[] = { currentRenderFinishedSemaphore };
	VkPipelineStageFlags waitPipelineStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };

	VkSubmitInfo submitInfo{};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &commandBuffer[currentFrame];
	submitInfo.waitSemaphoreCount = 1;
	submitInfo.pWaitSemaphores = waitSemaphores;
	submitInfo.pWaitDstStageMask = waitPipelineStages;
	submitInfo.signalSemaphoreCount = 1;
	submitInfo.pSignalSemaphores = signalSemaphores;

	if (vkQueueSubmit(graphicsQueue, 1, &submitInfo, inFlightFence[currentFrame]) != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to submit queue!");
	}

	VkSwapchainKHR swapChains[] = { swapChain };
	VkPresentInfoKHR presentInfo{};
	presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
	presentInfo.waitSemaphoreCount = 1;
	presentInfo.pWaitSemaphores = signalSemaphores;   // 等待同一个 renderFinished 信号量
	presentInfo.swapchainCount = 1;
	presentInfo.pSwapchains = swapChains;
	presentInfo.pImageIndices = &imageIndex;
	presentInfo.pResults = nullptr;

	results = vkQueuePresentKHR(presentQueue, &presentInfo);
	if (results == VK_ERROR_OUT_OF_DATE_KHR || results == VK_SUBOPTIMAL_KHR || framebufferResized)
	{
		recreateSwapChain();
		framebufferResized = false;
	}
	else if (results != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to present image!");
	}

	currentFrame = (currentFrame + 1) % MAX_FRAME;
}

uint32_t test::findMemoryTypes(uint32_t typeFilter, VkMemoryPropertyFlags properties)
{
	VkPhysicalDeviceMemoryProperties memProperties;
	vkGetPhysicalDeviceMemoryProperties(device, &memProperties);

	for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++)
	{
		if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties)
		{
			return i;
		}
	}
	throw std::runtime_error("Failed to find suitable memory type!");
}

void test::copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size)
{
	VkCommandBuffer commandBufferOneTime;

	beginCommandBuffer(commandBufferOneTime, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT, true);

	VkBufferCopy copyRegion{};
	copyRegion.size = size;
	//copyRegion.srcOffset = 0;
	//copyRegion.dstOffset = 0;
	vkCmdCopyBuffer(commandBufferOneTime, srcBuffer, dstBuffer, 1, &copyRegion);

	endCommandBuffer(commandBufferOneTime, true);
}

void test::createDescriptorSetLayout()
{
	VkDescriptorSetLayoutBinding uboLayoutBinding{};
	uboLayoutBinding.binding = 0;
	uboLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	uboLayoutBinding.descriptorCount = 1;
	uboLayoutBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
	uboLayoutBinding.pImmutableSamplers = nullptr;

	VkDescriptorSetLayoutBinding samplerLayoutBinding{};
	samplerLayoutBinding.binding = 1;
	samplerLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	samplerLayoutBinding.descriptorCount = 1;
	samplerLayoutBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
	samplerLayoutBinding.pImmutableSamplers = nullptr;

	std::array<VkDescriptorSetLayoutBinding, 2> bindings = {
		uboLayoutBinding,
		samplerLayoutBinding
	};

	VkDescriptorSetLayoutCreateInfo uboLayoutInfo{};
	uboLayoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	uboLayoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
	uboLayoutInfo.pBindings = bindings.data();

	if (vkCreateDescriptorSetLayout(logicDevice, &uboLayoutInfo, nullptr, &uboSetLayout) != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create ubo descriptor set layout!");
	}
}

void test::createDescriptorPool()
{
	std::array<VkDescriptorPoolSize, 2> poolSizes{};
	poolSizes[0].descriptorCount = MAX_FRAME;
	poolSizes[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	
	poolSizes[1].descriptorCount = MAX_FRAME;
	poolSizes[1].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;

	VkDescriptorPoolCreateInfo poolInfo{};
	poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	poolInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
	poolInfo.pPoolSizes = poolSizes.data();
	poolInfo.maxSets = MAX_FRAME;
	poolInfo.flags = 0;

	if (vkCreateDescriptorPool(logicDevice, &poolInfo, nullptr, &descriptorPool) != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create descriptor pool!");
	}
}

void test::createDescriptorSets()
{
	std::vector<VkDescriptorSetLayout> layouts(MAX_FRAME, uboSetLayout);

	VkDescriptorSetAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	allocInfo.pSetLayouts = layouts.data();
	allocInfo.descriptorPool = descriptorPool;
	allocInfo.descriptorSetCount = MAX_FRAME;

	descriptorSets.resize(MAX_FRAME);
	if (vkAllocateDescriptorSets(logicDevice, &allocInfo, descriptorSets.data()) != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to allocate descriptor sets!");
	}

	for (uint32_t index = 0; index < MAX_FRAME; index++)
	{
		VkDescriptorBufferInfo descriptorBufferInfo{};
		descriptorBufferInfo.buffer = uboBuffers[index];
		descriptorBufferInfo.offset = 0;
		descriptorBufferInfo.range = sizeof(UniformBufferObject);

		std::array<VkWriteDescriptorSet, 2> descriptorWrites{};
		descriptorWrites[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		descriptorWrites[0].dstSet = descriptorSets[index];
		descriptorWrites[0].dstBinding = 0;
		descriptorWrites[0].dstArrayElement = 0;
		descriptorWrites[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		descriptorWrites[0].descriptorCount = 1;
		descriptorWrites[0].pBufferInfo = &descriptorBufferInfo;

		VkDescriptorImageInfo descriptorImageInfo{};
		descriptorImageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		descriptorImageInfo.imageView = textureImageView;
		descriptorImageInfo.sampler = textureSampler;

		descriptorWrites[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		descriptorWrites[1].dstSet = descriptorSets[index];
		descriptorWrites[1].dstBinding = 1;
		descriptorWrites[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		descriptorWrites[1].descriptorCount = 1;
		descriptorWrites[1].pImageInfo = &descriptorImageInfo;

		vkUpdateDescriptorSets(logicDevice, descriptorWrites.size(), descriptorWrites.data(), 0, nullptr);
	}
}

void test::createUBOBuffers()
{
	VkDeviceSize size = sizeof(UniformBufferObject);
	VkBufferUsageFlags usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
	VkMemoryPropertyFlags properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

	uboBuffers.resize(MAX_FRAME);
	uboMemories.resize(MAX_FRAME);
	uboData.resize(MAX_FRAME);

	for (uint32_t index = 0; index < MAX_FRAME; index++)
	{
		createBuffer(size, usage, properties, uboBuffers[index], uboMemories[index]);
		vkMapMemory(logicDevice, uboMemories[index], 0, size, 0, &uboData[index]);
	}
}

void test::updateUBOBuffer(uint32_t currentFrame)
{
	static auto startTime = std::chrono::high_resolution_clock::now();
	auto currentTime = std::chrono::high_resolution_clock::now();

	float delta = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();

	UniformBufferObject UBO;
	 
	UBO.model = glm::rotate(glm::mat4(1), delta * glm::radians(90.f), glm::vec3(0.f, 0.f, 1.f));
	UBO.view = glm::lookAt(glm::vec3(2.f, 2.f, 2.f), glm::vec3(0.f, 0.f, 0.f), glm::vec3(0.f, 0.f, 1.f));
	UBO.proj = glm::perspective(glm::radians(45.f), swapChainImageExtent.width / (float)swapChainImageExtent.height, 0.1f, 100.f);
	UBO.proj[1][1] *= -1;

	memcpy(uboData[currentFrame], &UBO, sizeof(UBO));
}

void test::createVertexBuffer()
{
	VkDeviceSize bufferSize = sizeof(vertices[0]) * vertices.size();
	VkBufferUsageFlags stagingUsage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
	VkMemoryPropertyFlags stagingProperties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
		| VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

	VkBuffer stagingBuffer;
	VkDeviceMemory stagingMemory;

	createBuffer(bufferSize, stagingUsage, stagingProperties, stagingBuffer, stagingMemory);

	void* data;
	vkMapMemory(logicDevice, stagingMemory, 0, bufferSize, 0, &data);
	memcpy(data, vertices.data(), (size_t)bufferSize);
	vkUnmapMemory(logicDevice, stagingMemory);

	createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
		VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, VertexBuffer, VertexMemory);

	copyBuffer(stagingBuffer, VertexBuffer, bufferSize);

	vkDestroyBuffer(logicDevice, stagingBuffer, nullptr);
	vkFreeMemory(logicDevice, stagingMemory, nullptr);
}

void test::createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer& buffer, VkDeviceMemory& bufferMemory)
{
	VkBufferCreateInfo bufferInfo{};
	bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	bufferInfo.size = size;
	bufferInfo.usage = usage;
	bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	if (vkCreateBuffer(logicDevice, &bufferInfo, nullptr, &buffer) != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create vertex buffer!");
	}

	VkMemoryRequirements memRequirements;
	vkGetBufferMemoryRequirements(logicDevice, buffer, &memRequirements);

	VkMemoryAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	allocInfo.allocationSize = memRequirements.size;
	allocInfo.memoryTypeIndex = findMemoryTypes(memRequirements.memoryTypeBits, properties);

	if (vkAllocateMemory(logicDevice, &allocInfo, nullptr, &bufferMemory) != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to allocate memory");
	}

	vkBindBufferMemory(logicDevice, buffer, bufferMemory, 0);
}

void test::createIndexBuffer()
{
	VkDeviceSize bufferSize = sizeof(indices[0]) * indices.size();
	VkBufferUsageFlags stagingUsage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
	VkMemoryPropertyFlags properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

	VkBuffer stagingBuffer;
	VkDeviceMemory stagingMemory;
	createBuffer(bufferSize, stagingUsage, properties, stagingBuffer, stagingMemory);

	void* data;
	vkMapMemory(logicDevice, stagingMemory, 0, bufferSize, 0, &data);
	memcpy(data, indices.data(), bufferSize);
	vkUnmapMemory(logicDevice, stagingMemory);

	createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
		, IndexBuffer, IndexMemory);

	copyBuffer(stagingBuffer, IndexBuffer, bufferSize);

	vkDestroyBuffer(logicDevice, stagingBuffer, nullptr);
	vkFreeMemory(logicDevice, stagingMemory, nullptr);
}

void test::createTextureImage()
{
	int tex_width = 0, tex_height = 0, tex_channles = 0;
	stbi_uc* pixels = stbi_load(TEXTURE_PATH.c_str(), &tex_width, &tex_height, &tex_channles, STBI_rgb_alpha);
	VkDeviceSize texSize = tex_width * tex_height * 4;

	if (!pixels)
	{
		std::cerr << "Failed to load texture: " << stbi_failure_reason() << std::endl;
		std::cerr << "Tried path: " << TEXTURE_PATH << std::endl;
		throw std::runtime_error("Texture load failed!");
	}

	VkImageUsageFlags usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
	VkMemoryPropertyFlags properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
		VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

	VkBuffer stagingBuffer;
	VkDeviceMemory stagingMemory;
	createBuffer(texSize, usage, properties, stagingBuffer, stagingMemory);
	void* data;
	vkMapMemory(logicDevice, stagingMemory, 0, texSize, 0, &data);
	memcpy(data, pixels, texSize);
	vkUnmapMemory(logicDevice, stagingMemory);
	stbi_image_free(pixels);

	createImage(textureImage, textureImageMemory, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_TYPE_2D,
		{ (uint32_t)tex_width, (uint32_t)tex_height, 1 },
		1,   // ⭐ arrayLayers = 1
		VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
		1, VK_SAMPLE_COUNT_1_BIT);
	transitionImageLayout(textureImage, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
	copyBufferToImage(stagingBuffer, textureImage, (uint32_t)tex_width, (uint32_t)tex_height);
	transitionImageLayout(textureImage, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

	vkDestroyBuffer(logicDevice, stagingBuffer, nullptr);
	vkFreeMemory(logicDevice, stagingMemory, nullptr);
}

void test::copyBufferToImage(VkBuffer buffer, VkImage image, uint32_t width, uint32_t height)
{
	VkCommandBuffer commandBufferOneTime;
	beginCommandBuffer(commandBufferOneTime, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT, true);

	VkBufferImageCopy region{};
	region.bufferRowLength = 0;
	region.bufferImageHeight = 0;
	region.bufferOffset = 0;
	region.imageExtent = { width, height, 1 };
	region.imageOffset = { 0, 0, 0 };
	region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	region.imageSubresource.baseArrayLayer = 0;
	region.imageSubresource.layerCount = 1;
	region.imageSubresource.mipLevel = 0;  

	vkCmdCopyBufferToImage(commandBufferOneTime, buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

	endCommandBuffer(commandBufferOneTime, true);
}

void test::transitionImageLayout(VkImage image, VkFormat /*format*/, VkImageLayout oldLayout, VkImageLayout newLayout)
{
	VkCommandBuffer commandBufferOneTime;

	beginCommandBuffer(commandBufferOneTime, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT, true);

	// 配置 barrier...
	VkImageMemoryBarrier barrier{};
	barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	barrier.oldLayout = oldLayout;
	barrier.newLayout = newLayout;
	barrier.image = image;
	barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	barrier.subresourceRange.baseMipLevel = 0;
	barrier.subresourceRange.levelCount = 1;
	barrier.subresourceRange.baseArrayLayer = 0;
	barrier.subresourceRange.layerCount = 1;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;

	VkPipelineStageFlags srcStage, dstStage;
	if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED && newLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
	{
		barrier.srcAccessMask = 0;
		barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		srcStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
		dstStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
	}
	else if (oldLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
	{
		barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
		srcStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
		dstStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
	}
	else
	{
		// 可以添加其他布局转换的处理
		srcStage = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
		dstStage = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
	}

	vkCmdPipelineBarrier(commandBufferOneTime, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);

	endCommandBuffer(commandBufferOneTime, true);
}

void test::createTextureImageView()
{
	textureImageView = createImageView(textureImage, VK_FORMAT_R8G8B8A8_SRGB);
}

VkImageView test::createImageView(VkImage& image, VkFormat format)
{
	VkImageViewCreateInfo createInfo{};
	createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
	createInfo.image = image;
	createInfo.format = format;
	createInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
	createInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	createInfo.subresourceRange.baseArrayLayer = 0;
	createInfo.subresourceRange.baseMipLevel = 0;
	createInfo.subresourceRange.layerCount = 1;
	createInfo.subresourceRange.levelCount = 1;
	createInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
	createInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
	createInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
	createInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;

	VkImageView imageView;
	if (vkCreateImageView(logicDevice, &createInfo, nullptr, &imageView) != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create image view");
	}

	return imageView;
}

VkImageView test::createImageView(VkImage& image, VkFormat format, VkImageAspectFlags aspect)
{
	VkImageViewCreateInfo createInfo{};
	createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
	createInfo.image = image;
	createInfo.format = format;
	createInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
	createInfo.subresourceRange.aspectMask = aspect;
	createInfo.subresourceRange.baseArrayLayer = 0;
	createInfo.subresourceRange.baseMipLevel = 0;
	createInfo.subresourceRange.layerCount = 1;
	createInfo.subresourceRange.levelCount = 1;
	createInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
	createInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
	createInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
	createInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;

	VkImageView imageView;
	if (vkCreateImageView(logicDevice, &createInfo, nullptr, &imageView) != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create image view");
	}

	return imageView;
}

void test::createTextureSampler()
{
	VkSamplerCreateInfo createInfo{};
	createInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
	createInfo.magFilter = VK_FILTER_LINEAR;
	createInfo.minFilter = VK_FILTER_LINEAR;

	createInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	createInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	createInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;

	createInfo.anisotropyEnable = VK_TRUE;

	VkPhysicalDeviceProperties properties;
	vkGetPhysicalDeviceProperties(device, &properties);
	createInfo.maxAnisotropy = properties.limits.maxSamplerAnisotropy;
	createInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
	createInfo.unnormalizedCoordinates = VK_FALSE;
	createInfo.compareEnable = VK_FALSE;
	createInfo.compareOp = VK_COMPARE_OP_ALWAYS;

createInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
createInfo.mipLodBias = 0.f;
createInfo.minLod = 0.f;
createInfo.maxLod = 0.f;

if (vkCreateSampler(logicDevice, &createInfo, nullptr, &textureSampler) != VK_SUCCESS)
{
	throw std::runtime_error("Failed to create sampler!");
}
}

void test::createImage(VkImage& image, VkDeviceMemory& imageMemory, VkFormat format, VkImageType imageType,
	VkExtent3D extent, uint32_t arrayLayers, VkImageUsageFlags usage,
	uint32_t mipLevels, VkSampleCountFlagBits sampleCount)
{
	VkImageCreateInfo createInfo{};
	createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
	createInfo.format = format;
	createInfo.imageType = imageType;
	createInfo.extent = extent;
	createInfo.arrayLayers = arrayLayers;
	createInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
	createInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	createInfo.usage = usage;
	createInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	createInfo.mipLevels = mipLevels;
	createInfo.samples = sampleCount;

	if (vkCreateImage(logicDevice, &createInfo, nullptr, &image) != VK_SUCCESS)
		throw std::runtime_error("Failed to create Image");

	VkMemoryRequirements memRequirements;
	vkGetImageMemoryRequirements(logicDevice, image, &memRequirements);

	VkMemoryAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	allocInfo.allocationSize = memRequirements.size;
	allocInfo.memoryTypeIndex = findMemoryTypes(memRequirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

	if (vkAllocateMemory(logicDevice, &allocInfo, nullptr, &imageMemory) != VK_SUCCESS)
		throw std::runtime_error("Failed to allocate memory!");

	vkBindImageMemory(logicDevice, image, imageMemory, 0);
}

void test::createSyncObjects()
{
	VkSemaphoreCreateInfo semaphoreInfo{};
	semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

	VkFenceCreateInfo fenceInfo{};
	fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
	fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

	// 按帧分配 imageAvailableSemaphore 和 inFlightFence
	imageAvailableSemaphore.resize(MAX_FRAME);
	inFlightFence.resize(MAX_FRAME);
	for (uint32_t i = 0; i < MAX_FRAME; ++i)
	{
		if (vkCreateSemaphore(logicDevice, &semaphoreInfo, nullptr, &imageAvailableSemaphore[i]) != VK_SUCCESS ||
			vkCreateFence(logicDevice, &fenceInfo, nullptr, &inFlightFence[i]) != VK_SUCCESS)
		{
			throw std::runtime_error("Failed to create per-frame sync objects!");
		}
	}

	// 按交换链图像分配 renderFinishedSemaphores
	uint32_t imageCount = static_cast<uint32_t>(swapChainImages.size());
	renderFinishedSemaphores.resize(imageCount);
	for (uint32_t i = 0; i < imageCount; ++i)
	{
		if (vkCreateSemaphore(logicDevice, &semaphoreInfo, nullptr, &renderFinishedSemaphores[i]) != VK_SUCCESS)
		{
			throw std::runtime_error("Failed to create render finished semaphore!");
		}
	}
}

void test::createDepthResources()
{
	VkFormat format = findDepthFormat();

	createImage(depthImage, depthImageMemory, format, VK_IMAGE_TYPE_2D, { swapChainImageExtent.width, swapChainImageExtent.height, 1 },
		1, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, 1, VK_SAMPLE_COUNT_1_BIT);

	VkImageAspectFlags aspect = hasStencilComponent(format) ? VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT :
		VK_IMAGE_ASPECT_DEPTH_BIT;

	depthImageView = createImageView(depthImage, format, aspect);
}

bool test::hasStencilComponent(VkFormat format)
{
	return format == VK_FORMAT_D32_SFLOAT_S8_UINT || format == VK_FORMAT_D24_UNORM_S8_UINT;
}

VkFormat test::findSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features)
{
	for (VkFormat format : candidates)
	{
		VkFormatProperties properties;
		vkGetPhysicalDeviceFormatProperties(device, format, &properties);

		if (tiling == VK_IMAGE_TILING_LINEAR && (properties.linearTilingFeatures & features) == features ||
			(tiling == VK_IMAGE_TILING_OPTIMAL && (properties.optimalTilingFeatures & features) == features)) {
				return format;
			}
	}
}

VkFormat test::findDepthFormat()
{
	return findSupportedFormat({VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT},
		VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
}

void test::writeFile(const std::string& filePath, std::vector<char> Data, size_t dataSize)
{
	std::ofstream file(filePath, std::ios::out | std::ios::binary);
	if (!file.is_open())
	{
		throw std::runtime_error("Failed to open file!");
	}

	file.write(Data.data(), dataSize);
}

std::vector<char> test::readFile(const std::string& filePath)
{
	std::ifstream file(filePath, std::ios::ate | std::ios::binary);
	if (!file.is_open())
	{
		throw std::runtime_error("Failed to open file!");
	}
	size_t fileSize = (size_t)file.tellg();
	file.seekg(0);
	std::vector<char> fileData(fileSize);
	file.read(fileData.data(), fileSize);

	return fileData;
}

VkShaderModule test::createShaderModule(const std::vector<char>& code)
{
	VkShaderModuleCreateInfo createInfo{};
	createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	createInfo.codeSize = code.size();
	createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());
	VkShaderModule shaderModule;
	VkResult results;
	if ((results = vkCreateShaderModule(logicDevice, &createInfo, nullptr, &shaderModule)) != VK_SUCCESS)
	{
		switch (results)
		{
		case VK_ERROR_OUT_OF_HOST_MEMORY:
			std::cout << "The host is running low on memory!" << std::endl;
			break;
		case VK_ERROR_OUT_OF_DEVICE_MEMORY:
			std::cout << "The device is running low on memory!" << std::endl;
			break;
		default:
			std::cout << "Unknown Error!" << std::endl;
			break;
		}

		throw std::runtime_error("Failed to create shader module!");
	}
	return shaderModule;
}

void test::createGraphicsPipeline()
{
	std::vector<char> vertexCode = readFile("Debug/vertexShader.spv");
	std::vector<char> fragmentCode = readFile("Debug/fragmentShader.spv");
	VkShaderModule vertexShaderModule = createShaderModule(vertexCode);
	VkShaderModule fragmentShaderModule = createShaderModule(fragmentCode);
	VkPipelineShaderStageCreateInfo vertexStageInfo{};
	vertexStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	vertexStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
	vertexStageInfo.module = vertexShaderModule;
	vertexStageInfo.pName = "main";

	VkPipelineShaderStageCreateInfo fragmentStageInfo{};
	fragmentStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	fragmentStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
	fragmentStageInfo.module = fragmentShaderModule;
	fragmentStageInfo.pName = "main";

	VkPipelineShaderStageCreateInfo ShaderStageInfos[] = { vertexStageInfo, fragmentStageInfo };

	auto bindingDescription = Vertex::getBindingDescription();
	auto attributeDescription = Vertex::getAttributeDescription();

	VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
	vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
	vertexInputInfo.vertexBindingDescriptionCount = 1;
	vertexInputInfo.pVertexBindingDescriptions = &bindingDescription;
	vertexInputInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescription.size());
	vertexInputInfo.pVertexAttributeDescriptions = attributeDescription.data();

	VkPipelineInputAssemblyStateCreateInfo assemblyInfo{};
	assemblyInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	assemblyInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
	assemblyInfo.primitiveRestartEnable = VK_FALSE;

	VkViewport viewport{};
	viewport.x = 0.f;
	viewport.y = 0.f;
	viewport.width = (float)swapChainImageExtent.width;
	viewport.height = (float)swapChainImageExtent.height;
	viewport.minDepth = 0.f;
	viewport.maxDepth = 1.f;

	VkRect2D scissor{};
	scissor.offset = { 0, 0 };
	scissor.extent = swapChainImageExtent;

	VkPipelineRasterizationStateCreateInfo rasterizationInfo{};
	rasterizationInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	rasterizationInfo.depthClampEnable = VK_FALSE;
	rasterizationInfo.rasterizerDiscardEnable = VK_FALSE;
	rasterizationInfo.polygonMode = VK_POLYGON_MODE_FILL;
	rasterizationInfo.lineWidth = 1.f;
	rasterizationInfo.cullMode = VK_CULL_MODE_BACK_BIT;
	rasterizationInfo.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
	rasterizationInfo.depthBiasEnable = VK_FALSE;
	rasterizationInfo.depthBiasConstantFactor = 0.f;
	rasterizationInfo.depthBiasSlopeFactor = 0.f;
	rasterizationInfo.depthBiasClamp = 0.f;

	VkPipelineMultisampleStateCreateInfo multisampleInfo{};
	multisampleInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	multisampleInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
	multisampleInfo.sampleShadingEnable = VK_FALSE;
	multisampleInfo.minSampleShading = 0.5f;
	multisampleInfo.pSampleMask = nullptr;
	multisampleInfo.alphaToCoverageEnable = VK_FALSE;

	VkPipelineDepthStencilStateCreateInfo depthStencilInfo{};
	depthStencilInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
	depthStencilInfo.depthTestEnable = VK_TRUE;      // 开启深度测试
	depthStencilInfo.depthWriteEnable = VK_TRUE;     // 写入深度值
	depthStencilInfo.depthCompareOp = VK_COMPARE_OP_LESS; // 更近的片段通过
	depthStencilInfo.depthBoundsTestEnable = VK_FALSE;
	depthStencilInfo.stencilTestEnable = VK_FALSE;
	// 其他字段可保持 0

	VkPipelineColorBlendAttachmentState colorBlendAttachmentInfo{};
	colorBlendAttachmentInfo.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
		VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
	colorBlendAttachmentInfo.blendEnable = VK_TRUE;
	colorBlendAttachmentInfo.colorBlendOp = VK_BLEND_OP_ADD;
	colorBlendAttachmentInfo.alphaBlendOp = VK_BLEND_OP_ADD;
	colorBlendAttachmentInfo.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
	colorBlendAttachmentInfo.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
	colorBlendAttachmentInfo.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
	colorBlendAttachmentInfo.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;

	VkPipelineColorBlendStateCreateInfo colorBlendInfo{};
	colorBlendInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	colorBlendInfo.logicOpEnable = VK_FALSE;
	colorBlendInfo.logicOp = VK_LOGIC_OP_COPY;
	colorBlendInfo.pAttachments = &colorBlendAttachmentInfo;
	colorBlendInfo.attachmentCount = 1;
	colorBlendInfo.blendConstants[0] = 0.f;
	colorBlendInfo.blendConstants[1] = 0.f;
	colorBlendInfo.blendConstants[2] = 0.f;
	colorBlendInfo.blendConstants[3] = 0.f;

	VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
	pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
	pipelineLayoutInfo.setLayoutCount = 1;
	pipelineLayoutInfo.pSetLayouts = &uboSetLayout;
	pipelineLayoutInfo.pushConstantRangeCount = 0;
	pipelineLayoutInfo.pPushConstantRanges = nullptr;

	if (vkCreatePipelineLayout(logicDevice, &pipelineLayoutInfo, nullptr, &pipelineLayout) != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create pipeline layout!");
	}

	std::vector<VkDynamicState> dynamicStates = {
		VK_DYNAMIC_STATE_VIEWPORT,
		VK_DYNAMIC_STATE_SCISSOR
	};

	VkPipelineDynamicStateCreateInfo dynamicInfo{};
	dynamicInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
	dynamicInfo.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
	dynamicInfo.pDynamicStates = dynamicStates.data();

	VkRect2D   dummyScissor{};
	VkPipelineViewportStateCreateInfo viewportInfo{};
	viewportInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	viewportInfo.viewportCount = 1;              // 我用 1 个视口
	viewportInfo.pViewports = &viewport; // 必须给个非空地址
	viewportInfo.scissorCount = 1;              // 我用 1 个裁剪矩形
	viewportInfo.pScissors = &dummyScissor;  // 必须给个非空地址

	VkGraphicsPipelineCreateInfo createInfo{};
	createInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	createInfo.stageCount = 2;
	createInfo.pStages = ShaderStageInfos;
	createInfo.pVertexInputState = &vertexInputInfo;
	createInfo.pInputAssemblyState = &assemblyInfo;
	createInfo.pViewportState = &viewportInfo;
	createInfo.pRasterizationState = &rasterizationInfo;
	createInfo.pMultisampleState = &multisampleInfo;
	createInfo.pDepthStencilState = &depthStencilInfo;
	createInfo.pColorBlendState = &colorBlendInfo;
	createInfo.pDynamicState = &dynamicInfo;
	createInfo.layout = pipelineLayout;
	createInfo.renderPass = renderPass;
	createInfo.subpass = 0;
	createInfo.basePipelineHandle = VK_NULL_HANDLE;

	std::vector<char> cacheData = readFile(pipelineCachePath);
	
	VkPipelineCacheCreateInfo cacheInfo{};
	cacheInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
	cacheInfo.initialDataSize = cacheData.size();
	cacheInfo.pInitialData = cacheData.data();
	VkPipelineCache cache;

	if (vkCreatePipelineCache(logicDevice, &cacheInfo, nullptr, &cache) == VK_SUCCESS)
	{
		if (vkCreateGraphicsPipelines(logicDevice, cache, 1, &createInfo, nullptr, &graphicsPipeline) != VK_SUCCESS)
		{
			throw std::runtime_error("Failed to create graphics pipeline");
		}

		size_t cacheSize_;
		vkGetPipelineCacheData(logicDevice, cache, &cacheSize_, nullptr);
		std::vector<char> cacheData_(cacheSize_);
		vkGetPipelineCacheData(logicDevice, cache, &cacheSize_, cacheData_.data());
		writeFile(pipelineCachePath, cacheData_, cacheSize_);
		vkDestroyPipelineCache(logicDevice, cache, nullptr);
	}
	else
	{
		if (vkCreateGraphicsPipelines(logicDevice, VK_NULL_HANDLE, 1, &createInfo, nullptr, &graphicsPipeline) != VK_SUCCESS)
		{
			throw std::runtime_error("Failed to create graphics pipeline");
		}
	}

	vkDestroyShaderModule(logicDevice, vertexShaderModule, nullptr);
	vkDestroyShaderModule(logicDevice, fragmentShaderModule, nullptr);
}

bool test::checkValidationLayerSupport() 
{
	uint32_t availableLayerCount;
	vkEnumerateInstanceLayerProperties(&availableLayerCount, nullptr);
	std::vector<VkLayerProperties>availableLayerProperties(availableLayerCount);
	vkEnumerateInstanceLayerProperties(&availableLayerCount, availableLayerProperties.data());

	for (const char* LayerName : LayerNames)
	{
		bool layerFound = false;
		for (const auto& layerProperty : availableLayerProperties)
		{
			if (strcmp(LayerName, layerProperty.layerName) == 0)
			{
				layerFound = true;
				break;
			}
		}

		if (layerFound == false)
		{
			return false;
		}
	}

	return true;
}

void test::createInstance()
{
	if (enabledValidationLayer && !checkValidationLayerSupport())
	{
		throw std::runtime_error("Validation layer is not available!");
	}

	VkApplicationInfo appInfo{};
	appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	appInfo.pApplicationName = "Vulkan";
	appInfo.apiVersion = VK_MAKE_VERSION(1, 0, 0);
	appInfo.engineVersion = VK_API_VERSION_1_4;
	appInfo.pEngineName = "No Engine";
	appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);

	uint32_t glfwExtensionCount;
	const char** glfwExtensions;
	glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

	std::vector<const char*> Extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);

	if (enabledValidationLayer)
	{
		Extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
	}

	VkInstanceCreateInfo createInfo{};
	createInfo.sType = VkStructureType::VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
	createInfo.pApplicationInfo = &appInfo;
	createInfo.enabledExtensionCount = Extensions.size();
	createInfo.ppEnabledExtensionNames = Extensions.data();

	if (enabledValidationLayer) {
		VkDebugUtilsMessengerCreateInfoEXT createInfoEXT;
		createInfo.enabledLayerCount = LayerNames.size();
		createInfo.ppEnabledLayerNames = LayerNames.data();
		populateDebugUtilsMessengerCreateInfo(createInfoEXT);
		createInfo.pNext = (VkDebugUtilsMessengerCreateInfoEXT*) &createInfoEXT;
	}
	else {
		createInfo.enabledLayerCount = 0;
		createInfo.ppEnabledLayerNames = nullptr;
	}

	VkResult results;
	if ((results = vkCreateInstance(&createInfo, nullptr, &instance)) != VK_SUCCESS)
	{
		switch (results)
		{
		case VK_ERROR_INCOMPATIBLE_DRIVER:
			std::cout << "Driver isesn't suppored by Vulkan!" << std::endl;
			break;
		case VK_ERROR_EXTENSION_NOT_PRESENT:
			std::cout << "Vulkan couldn't support extensions!" << std::endl;
			break;
		default:
			std::cout << "Unknown Error!" << std::endl;
			break;
		}
		throw std::runtime_error("Failed to create instance");
	}
}

void test::framebufferResizeCallBack(GLFWwindow* window, int width, int height)
{
	auto app = reinterpret_cast<test*>(glfwGetWindowUserPointer(window));
	app->framebufferResized = true;
}

test::~test()
{
	cleanupAll();
}

void test::populateDebugUtilsMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& debugUtilsMessenger)
{
	debugUtilsMessenger = {};
	debugUtilsMessenger.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
	debugUtilsMessenger.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT |
		VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
		VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT;

	debugUtilsMessenger.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
		VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
	debugUtilsMessenger.pfnUserCallback = debugCallBack;
	debugUtilsMessenger.pUserData = nullptr;
}

void test::setupMessenger()
{
	if(enabledValidationLayer == false)	return;

	VkDebugUtilsMessengerCreateInfoEXT createInfo;
	populateDebugUtilsMessengerCreateInfo(createInfo);

	if (createDebugUtilsMessenger(instance, &createInfo, nullptr, &debugMessenger) != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create debug utils messenger");
	}
}

VKAPI_ATTR VkBool32 VKAPI_CALL test::debugCallBack(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
	VkDebugUtilsMessageTypeFlagsEXT messageType, const VkDebugUtilsMessengerCallbackDataEXT* messageData,
	void* pUserData)
{
	if (messageSeverity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
	{
		std::cerr << "Validation Layer:" << messageData->pMessage << std::endl;
		return VK_TRUE;
	}
	
	return VK_FALSE;
}

VkResult test::createDebugUtilsMessenger(VkInstance c_instance, VkDebugUtilsMessengerCreateInfoEXT* c_createInfo,
	VkAllocationCallbacks* c_allocation, VkDebugUtilsMessengerEXT* c_debugMessenger)
{
	auto func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(c_instance, "vkCreateDebugUtilsMessengerEXT");
	if (func == nullptr)
	{
		return VK_ERROR_EXTENSION_NOT_PRESENT;
	}
	else {
		return func(c_instance, c_createInfo, c_allocation, c_debugMessenger);
	}
}

void test::initWindow()
{
	if (glfwInit() == GLFW_FALSE)
	{
		throw std::runtime_error("Failed to init glfw");
	}

	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

	window = glfwCreateWindow(w_info.width, w_info.height, w_info.title.c_str(), nullptr, nullptr);

	if (window == nullptr)
	{
		throw std::runtime_error("Failed to create window!");
	}

	glfwSetWindowUserPointer(window, this);
	glfwSetFramebufferSizeCallback(window, framebufferResizeCallBack);
}

void test::run()
{
	while (!glfwWindowShouldClose(window))
	{
		glfwPollEvents();
		drawFrame();
	}
}

void test::cleanupAll()
{
	cleanupVulkan();
	cleanupWindow();
}

void test::cleanupVulkan()
{
	// 1. 必须先等待所有命令执行完毕
	vkDeviceWaitIdle(logicDevice);

	// 2. 销毁同步对象（不再被使用）
	for (uint32_t i = 0; i < MAX_FRAME; i++) {
		vkDestroySemaphore(logicDevice, imageAvailableSemaphore[i], nullptr);
		vkDestroyFence(logicDevice, inFlightFence[i], nullptr);
	}
	for (auto& sem : renderFinishedSemaphores)
		vkDestroySemaphore(logicDevice, sem, nullptr);

	// 3. 销毁命令池（会自动释放所有命令缓冲区）
	vkDestroyCommandPool(logicDevice, commandPool, nullptr);

	// 4. 先销毁描述符池（这会释放所有描述符集，解除对 sampler/imageView 的引用）
	vkDestroyDescriptorPool(logicDevice, descriptorPool, nullptr);
	vkDestroyDescriptorSetLayout(logicDevice, uboSetLayout, nullptr);

	// 5. 现在可以安全销毁 sampler 和 imageView
	vkDestroySampler(logicDevice, textureSampler, nullptr);
	vkDestroyImageView(logicDevice, textureImageView, nullptr);

	// 6. 销毁纹理图像及其内存
	vkDestroyImage(logicDevice, textureImage, nullptr);
	vkFreeMemory(logicDevice, textureImageMemory, nullptr);

	// 7. 销毁 Framebuffer 和 ImageView（交换链相关的）
	for (auto& frameBuffer : swapChainFrameBuffers)
		if (frameBuffer != VK_NULL_HANDLE)
			vkDestroyFramebuffer(logicDevice, frameBuffer, nullptr);
	swapChainFrameBuffers.clear();

	for (const auto& imageView : imageViews)
		vkDestroyImageView(logicDevice, imageView, nullptr);
	imageViews.clear();

	vkDestroyImageView(logicDevice, depthImageView, nullptr);
	vkDestroyImage(logicDevice, depthImage, nullptr);
	vkFreeMemory(logicDevice, depthImageMemory, nullptr);

	// 8. 销毁 SwapChain
	vkDestroySwapchainKHR(logicDevice, swapChain, nullptr);

	// 9. 销毁 Pipeline 相关
	if (pipelineLayout != VK_NULL_HANDLE)
		vkDestroyPipelineLayout(logicDevice, pipelineLayout, nullptr);
	if (graphicsPipeline != VK_NULL_HANDLE)
		vkDestroyPipeline(logicDevice, graphicsPipeline, nullptr);
	if (renderPass != VK_NULL_HANDLE)
		vkDestroyRenderPass(logicDevice, renderPass, nullptr);
	// 注意：你代码中的 cacheData 实际应该是 pipelineCache 变量，请确认一致
	// if (pipelineCache != VK_NULL_HANDLE) vkDestroyPipelineCache(...);

	// 10. 销毁顶点/索引缓冲区
	vkDestroyBuffer(logicDevice, VertexBuffer, nullptr);
	vkFreeMemory(logicDevice, VertexMemory, nullptr);
	vkDestroyBuffer(logicDevice, IndexBuffer, nullptr);
	vkFreeMemory(logicDevice, IndexMemory, nullptr);

	// 11. 销毁 UBO 缓冲区
	for (uint32_t index = 0; index < MAX_FRAME; index++) {
		vkDestroyBuffer(logicDevice, uboBuffers[index], nullptr);
		vkFreeMemory(logicDevice, uboMemories[index], nullptr);
	}

	// 12. 销毁 Surface 和 Device
	vkDestroySurfaceKHR(instance, surface, nullptr);
	vkDestroyDevice(logicDevice, nullptr);

	// 13. 销毁 Debug Messenger 和 Instance
	if (enabledValidationLayer)
		destroyDebugUtilsMessenger(instance, debugMessenger, nullptr);
	vkDestroyInstance(instance, nullptr);
}

void test::cleanupWindow()
{
	glfwDestroyWindow(window);
	glfwTerminate();
}