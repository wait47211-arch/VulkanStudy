#include <iostream>
#include <string>
#include "vector"
#include "set"
#include <optional>

#define GLFW_INCLUDE_VULKAN
#include <glfw3.h>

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

class test {
public:
	test();
	test(windowInfo wi);
	~test();

	void run();
	void createInstance();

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
	void GetSwapChainImages(std::vector<VkImage>& images);
	void createImageView();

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
};