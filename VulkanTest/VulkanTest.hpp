#include <iostream>
#include <string>
#include "vector"
#include "set"
#include <array>
#include <optional>

#include <glm/glm.hpp>

#define VK_USE_PLATFORM_WIN32_KHR
#define NOMINMAX
#define GLFW_INCLUDE_VULKAN
#include <glfw3.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <glfw3native.h>

struct windowInfo 
{
	int width;
	int height;
	std::string title;
};

struct queueFamily
{
	std::optional<uint32_t> graphicsQueueFamily;
	std::optional<uint32_t> presentQueueFamily;
	bool isComplete(){
		return graphicsQueueFamily.has_value() &&
			presentQueueFamily.has_value();
	}
};

struct SwapChainDetails 
{
	VkSurfaceCapabilitiesKHR cap;
	std::vector <VkSurfaceFormatKHR> formats;
	std::vector<VkPresentModeKHR> modes;
};

struct UniformBufferObject {
	glm::mat4 model;
	glm::mat4 view;
	glm::mat4 proj;
};

struct Vertex {
	glm::vec3 inPosition;
	glm::vec3 inColor;
	glm::vec2 inTexCoord;

	static VkVertexInputBindingDescription getBindingDescription() {
		VkVertexInputBindingDescription bindingDescription{};
		bindingDescription.binding = 0;
		bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
		bindingDescription.stride = sizeof(Vertex);

		return bindingDescription;
	}

	static std::array<VkVertexInputAttributeDescription, 3> getAttributeDescription() {
		std::array<VkVertexInputAttributeDescription, 3> attributeDescription{};
		attributeDescription[0].binding = 0;
		attributeDescription[0].format = VK_FORMAT_R32G32B32_SFLOAT;
		attributeDescription[0].location = 0;
		attributeDescription[0].offset = offsetof(Vertex, inPosition);

		attributeDescription[1].binding = 0;
		attributeDescription[1].format = VK_FORMAT_R32G32B32_SFLOAT;
		attributeDescription[1].location = 1;
		attributeDescription[1].offset = offsetof(Vertex, inColor);

		attributeDescription[2].binding = 0;
		attributeDescription[2].format = VK_FORMAT_R32G32_SFLOAT;
		attributeDescription[2].location = 2;
		attributeDescription[2].offset = offsetof(Vertex, inTexCoord);

		return attributeDescription;
	}
};

const std::vector<Vertex> vertices = {
	{{-0.5f, -0.5f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}},
	{{0.5f, -0.5f, 0.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},
	{{0.5f, 0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
	{{-0.5f, 0.5f, 0.0f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}},

	{{-0.5f, -0.5f, -0.5f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}},
	{{0.5f, -0.5f, -0.5f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},
	{{0.5f, 0.5f, -0.5f},{0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
	{{-0.5f, 0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}}
};

const std::vector<uint32_t> indices = {
	0, 1, 2, 2, 3, 0,
	4, 5, 6, 6, 7, 4
};

#ifdef NODEBUG
const bool enabledValidationLayer = false;
#else
const bool enabledValidationLayer = true;
#endif

const std::vector<const char*> LayerNames = {
	"VK_LAYER_KHRONOS_validation"
};

const std::vector<const char*> deviceExtensions = {
	VK_KHR_SWAPCHAIN_EXTENSION_NAME
};

const uint32_t MAX_FRAME = 2;

const std::string pipelineCachePath = "Cache/pipelineConfig.config";

const std::string TEXTURE_PATH = "D:/Fork/VulkanStudy/VulkanTest/Textures/texture01.png";

class test {
public:
	test();
	test(windowInfo wi);
	~test();

	void run();
	void createInstance();

public:
	static void framebufferResizeCallBack(GLFWwindow* window, int width, int height);

private:
	void initWindow();
	void cleanupWindow();
	void cleanupAll();
	void cleanupVulkan();
	bool checkValidationLayerSupport();
	void setupMessenger();
	void populateDebugUtilsMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& debugUtilsMessenger);
	VkResult createDebugUtilsMessenger(VkInstance c_instance, VkDebugUtilsMessengerCreateInfoEXT* c_createInfo,
		VkAllocationCallbacks* c_allocation, VkDebugUtilsMessengerEXT* c_debugMessenger);
	void initVulkan();
	void pickupPhysicalDevice();
	void createSurface();
	queueFamily findQueueFamilyIndex(VkPhysicalDevice c_device);
	void createLogicDevice();
	bool isDeviceSuitable(VkPhysicalDevice c_device);
	bool checkDeviceExtensionSupported(VkPhysicalDevice c_device);
	void destroyDebugUtilsMessenger(VkInstance c_instance, VkDebugUtilsMessengerEXT c_debugMessenger, VkAllocationCallbacks* c_allocation);
	SwapChainDetails querySwapChainSupport(VkPhysicalDevice c_device);
	VkSurfaceCapabilitiesKHR GetSurfaceCap(VkPhysicalDevice c_device);
	std::vector<VkSurfaceFormatKHR> GetSurfaceFmt(VkPhysicalDevice c_device);
	std::vector<VkPresentModeKHR> GetSurfacePM(VkPhysicalDevice c_device);
	VkSurfaceFormatKHR chooseSurfaceFmt(const SwapChainDetails& details);
	VkPresentModeKHR choosePresentMode(const SwapChainDetails& details);
	VkExtent2D chooseExtent2D(const SwapChainDetails& details);
	void createSwapChain();
	void recreateSwapChain();
	void GetSwapChainImages(std::vector<VkImage>& images);
	void createImageView();
	void createRenderPass();
	void createFrameBuffers();
	void createCommandPool();
	void beginCommandBuffer(VkCommandBuffer& readyCommandBuffer, VkCommandBufferUsageFlags flags, bool isCreated);
	void endCommandBuffer(VkCommandBuffer& readyCommandBuffer, bool isSubmited);
	void recordCommandBuffer(VkCommandBuffer recordCommandBuffer, uint32_t imageIndex, uint32_t currentFrame);
	void drawFrame();
private:
	void createSyncObjects();
	void createCommandBuffer();
	void createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties,
		VkBuffer& buffer, VkDeviceMemory& bufferMemory);
	void copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size);
	void createVertexBuffer();
	void createIndexBuffer();
	uint32_t findMemoryTypes(uint32_t typeFilter, VkMemoryPropertyFlags properties);

private:
	void createDescriptorSetLayout();
	void createDescriptorPool();
	void createDescriptorSets();
	void createUBOBuffers();
	void updateUBOBuffer(uint32_t currentFrame);

private:
	void createTextureImage();
	void createImage(VkImage& image, VkDeviceMemory& imageMemory, VkFormat format, VkImageType imageType,
		VkExtent3D extent, uint32_t arrayLayers, VkImageUsageFlags usage,
		uint32_t mipLevels, VkSampleCountFlagBits sampleCount);
	void transitionImageLayout(VkImage image, VkFormat, VkImageLayout oldLayout, VkImageLayout newLayout);
	void copyBufferToImage(VkBuffer buffer, VkImage image, uint32_t width, uint32_t height);
	void createTextureImageView();
	void createTextureSampler();
	VkImageView createImageView(VkImage& image, VkFormat format);
	VkImageView createImageView(VkImage& image, VkFormat format, VkImageAspectFlags aspect);

private:
	void createDepthResources();
	VkFormat findDepthFormat();
	VkFormat findSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features);
	bool hasStencilComponent(VkFormat format);

private:
	static std::vector<char> readFile(const std::string& filePath);
	void writeFile(const std::string& filePath, std::vector<char> Data, size_t dataSize);
	VkShaderModule createShaderModule(const std::vector<char>& code);
	void createGraphicsPipeline();

private:
	static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallBack(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
		VkDebugUtilsMessageTypeFlagsEXT messageType, const VkDebugUtilsMessengerCallbackDataEXT* messageData,
		void* pUserData);

private:
	windowInfo w_info;
	GLFWwindow* window;
	VkInstance instance;
	VkDebugUtilsMessengerEXT debugMessenger;
	VkPhysicalDevice device;
	VkDevice logicDevice;
	VkSurfaceKHR surface;
	queueFamily q_Family;
	VkSwapchainKHR swapChain;
	VkFormat swapChainImageFormat;
	VkExtent2D swapChainImageExtent;
	std::vector<VkImage> swapChainImages;
	std::vector<VkImageView> imageViews;
	VkQueue graphicsQueue;
	VkQueue presentQueue;
	VkPipelineLayout pipelineLayout;
	VkPipeline graphicsPipeline;
	VkRenderPass renderPass;
	VkPipelineCache cacheData;
	std::vector<VkFramebuffer> swapChainFrameBuffers;
	VkCommandPool commandPool;
	std::vector<VkCommandBuffer> commandBuffer;

	bool framebufferResized;
private:
	std::vector<VkSemaphore> imageAvailableSemaphore;
	std::vector<VkSemaphore> renderFinishedSemaphores; // 存储与交换链图像数量相同的信号量
	std::vector<VkFence> inFlightFence;

private:
	VkBuffer VertexBuffer;
	VkDeviceMemory VertexMemory;
	VkBuffer IndexBuffer;
	VkDeviceMemory IndexMemory;
	std::vector<VkBuffer> uboBuffers;
	std::vector<VkDeviceMemory> uboMemories;
	std::vector<void*> uboData;
	VkImage textureImage;
	VkDeviceMemory textureImageMemory;

private:
	VkDescriptorSetLayout uboSetLayout;
	VkDescriptorPool descriptorPool;
	std::vector<VkDescriptorSet> descriptorSets;

private:
	VkSampler textureSampler;
	VkImageView textureImageView;

private:
	VkImage depthImage;
	VkDeviceMemory depthImageMemory;
	VkImageView depthImageView;
};