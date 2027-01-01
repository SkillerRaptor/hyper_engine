/*
 * Copyright (c) 2027-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_rhi/vulkan/vulkan_surface.hpp"

#include <SDL3/SDL_vulkan.h>

#include <hyper_platform/window.hpp>

#include "hyper_rhi/vulkan/vulkan_device.hpp"
#include "hyper_rhi/vulkan/vulkan_instance.hpp"
#include "hyper_rhi/vulkan/vulkan_macros.hpp"

namespace he::rhi {

core::Result<VulkanSurface>
    VulkanSurface::create(const platform::Window &window, const VulkanInstance &instance, const VulkanDevice &device)
{
    core::Result<VkSurfaceKHR> surface = create_surface(window, instance);
    HE_TRY_WITH_CTX(surface, "Failed to create surface");

    core::Result<Swapchain> swapchain = create_swapchain(window, device, surface.value(), VK_NULL_HANDLE);
    HE_TRY_WITH_CTX(swapchain, "Failed to create swapchain");

    return VulkanSurface(
        instance.instance(),
        device.device(),
        surface.value(),
        swapchain->swapchain,
        swapchain->images,
        swapchain->image_views);
}

VulkanSurface::~VulkanSurface()
{
    if (m_instance != VK_NULL_HANDLE) {
        if (m_device != VK_NULL_HANDLE) {
            for (const VkImageView image_view : m_swapchain_image_views) {
                vkDestroyImageView(m_device, image_view, nullptr);
            }

            vkDestroySwapchainKHR(m_device, m_swapchain, nullptr);
        }

        vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
    }
}

core::Result<VkSurfaceKHR> VulkanSurface::create_surface(const platform::Window &window, const VulkanInstance &instance)
{
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    if (!SDL_Vulkan_CreateSurface(window.native_handle(), instance.instance(), nullptr, &surface)) {
        return HE_ERR("Failed to create vulkan surface: {}", SDL_GetError());
    }

    return surface;
}

core::Result<VulkanSurface::Swapchain> VulkanSurface::create_swapchain(
    const platform::Window &window,
    const VulkanDevice &device,
    const VkSurfaceKHR surface,
    const VkSwapchainKHR old_swapchain)
{
    core::Result<VkExtent2D> extent = choose_extent(window, device, surface);
    HE_TRY_WITH_CTX(extent, "Failed to choose surface extent");

    core::Result<VkSurfaceFormatKHR> surface_format = choose_surface_format(device, surface);
    HE_TRY_WITH_CTX(extent, "Failed to choose surface format");

    core::Result<VkPresentModeKHR> present_mode = choose_present_mode(device, surface);
    HE_TRY_WITH_CTX(extent, "Failed to choose surface present mode");

    VkSurfaceCapabilitiesKHR capabilities;
    HE_VK_CHECK(
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device.physical_device(), surface, &capabilities),
        "Failed to get physical device surface capabilities");

    u32 min_image_count = capabilities.minImageCount + 1;
    if (capabilities.maxImageCount > 0 && min_image_count > capabilities.maxImageCount) {
        min_image_count = capabilities.maxImageCount;
    }

    const VkSwapchainCreateInfoKHR create_info = {
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .pNext = nullptr,
        .flags = 0,
        .surface = surface,
        .minImageCount = min_image_count,
        .imageFormat = surface_format->format,
        .imageColorSpace = surface_format->colorSpace,
        .imageExtent = extent.value(),
        .imageArrayLayers = 1,
        .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 0,
        .pQueueFamilyIndices = nullptr,
        .preTransform = capabilities.currentTransform,
        .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        .presentMode = present_mode.value(),
        .clipped = true,
        .oldSwapchain = old_swapchain,
    };

    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    HE_VK_CHECK(
        vkCreateSwapchainKHR(device.device(), &create_info, nullptr, &swapchain),
        "Failed to create vulkan swapchain");

    u32 image_count = 0;
    HE_VK_CHECK(
        vkGetSwapchainImagesKHR(device.device(), swapchain, &image_count, nullptr),
        "Failed to get swapchain images");

    std::vector<VkImage> images(image_count);
    HE_VK_CHECK(
        vkGetSwapchainImagesKHR(device.device(), swapchain, &image_count, images.data()),
        "Failed to get swapchain images");

    std::vector<VkImageView> image_views;
    for (const VkImage image : images) {
        constexpr VkComponentMapping component_mapping = {
            .r = VK_COMPONENT_SWIZZLE_IDENTITY,
            .g = VK_COMPONENT_SWIZZLE_IDENTITY,
            .b = VK_COMPONENT_SWIZZLE_IDENTITY,
            .a = VK_COMPONENT_SWIZZLE_IDENTITY,
        };

        constexpr VkImageSubresourceRange subresource_range = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = 1,
        };

        const VkImageViewCreateInfo image_view_create_info = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .image = image,
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = surface_format->format,
            .components = component_mapping,
            .subresourceRange = subresource_range,
        };

        VkImageView image_view = VK_NULL_HANDLE;
        HE_VK_CHECK(
            vkCreateImageView(device.device(), &image_view_create_info, nullptr, &image_view),
            "Failed to create vulkan image view");

        image_views.push_back(image_view);
    }

    return Swapchain {
        .swapchain = swapchain,
        .images = images,
        .image_views = image_views,
    };
}

core::Result<VkExtent2D>
    VulkanSurface::choose_extent(const platform::Window &window, const VulkanDevice &device, const VkSurfaceKHR surface)
{
    VkSurfaceCapabilitiesKHR capabilities = { };
    HE_VK_CHECK(
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device.physical_device(), surface, &capabilities),
        "Failed to get physical device surface capabilities");

    VkExtent2D current_extent = {
        .width = capabilities.currentExtent.width,
        .height = capabilities.currentExtent.height,
    };

    const auto [width, height] = window.size();
    if (current_extent.width == std::numeric_limits<uint32_t>::max()) {
        current_extent.width = std::clamp(width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
    }

    if (current_extent.height == std::numeric_limits<uint32_t>::max()) {
        current_extent.height
            = std::clamp(height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
    }

    return current_extent;
}

core::Result<VkSurfaceFormatKHR>
    VulkanSurface::choose_surface_format(const VulkanDevice &device, const VkSurfaceKHR surface)
{
    u32 surface_format_count = 0;
    HE_VK_CHECK(
        vkGetPhysicalDeviceSurfaceFormatsKHR(device.physical_device(), surface, &surface_format_count, nullptr),
        "Failed to get physical device surface formats");

    std::vector<VkSurfaceFormatKHR> surface_formats(surface_format_count);
    HE_VK_CHECK(
        vkGetPhysicalDeviceSurfaceFormatsKHR(
            device.physical_device(),
            surface,
            &surface_format_count,
            surface_formats.data()),
        "Failed to get physical device surface formats");

    for (const VkSurfaceFormatKHR surface_format : surface_formats) {
        if (surface_format.format == VK_FORMAT_B8G8R8A8_SRGB
            && surface_format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            return surface_format;
        }
    }

    return surface_formats[0];
}

core::Result<VkPresentModeKHR>
    VulkanSurface::choose_present_mode(const VulkanDevice &device, const VkSurfaceKHR surface)
{
    u32 present_mode_count = 0;
    HE_VK_CHECK(
        vkGetPhysicalDeviceSurfacePresentModesKHR(device.physical_device(), surface, &present_mode_count, nullptr),
        "Failed to get physical device surface present modes");

    std::vector<VkPresentModeKHR> present_modes(present_mode_count);
    HE_VK_CHECK(
        vkGetPhysicalDeviceSurfacePresentModesKHR(
            device.physical_device(),
            surface,
            &present_mode_count,
            present_modes.data()),
        "Failed to get physical device surface present modes");

    for (const VkPresentModeKHR present_mode : present_modes) {
        if (present_mode == VK_PRESENT_MODE_MAILBOX_KHR) {
            return present_mode;
        }
    }

    return present_modes[0];
}

} // namespace he::rhi
