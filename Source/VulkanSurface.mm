// VulkanSurface.mm
// Objective-C++ bridge: NSView → CAMetalLayer → VkSurfaceKHR

#import <Cocoa/Cocoa.h>
#import <QuartzCore/CAMetalLayer.h>
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_metal.h>

// Creates a child NSView with a CAMetalLayer at the given JUCE-space bounds
// (origin top-left of parent). parentHeight is the total NSView height so
// we can flip the Y coordinate into AppKit space (origin bottom-left).
// Returns an opaque handle to the child NSView (retained).
void* createMetalChildView(void* parentViewHandle,
                           int /*parentHeight_unused*/,
                           int juceX, int juceY,
                           int w,     int h)
{
    NSView* parent = (__bridge NSView*)parentViewHandle;

    // JUCE NSViews return YES for isFlipped, meaning y=0 is at the TOP —
    // the same convention as JUCE coordinates. Use juceY directly.
    // For any non-flipped parent (rare), fall back to the AppKit flip.
    NSRect frame;
    if ([parent isFlipped]) {
        frame = NSMakeRect(juceX, juceY, w, h);
    } else {
        int parentH = (int)parent.bounds.size.height;
        frame = NSMakeRect(juceX, parentH - juceY - h, w, h);
    }

    NSView* child = [[NSView alloc] initWithFrame:frame];

    CAMetalLayer* layer  = [CAMetalLayer layer];
    layer.frame          = child.bounds;
    layer.autoresizingMask = kCALayerWidthSizable | kCALayerHeightSizable;
    layer.opaque         = YES;
    layer.pixelFormat    = MTLPixelFormatBGRA8Unorm;

    [child setLayer:layer];
    [child setWantsLayer:YES];
    [parent addSubview:child];

    return (__bridge_retained void*)child;
}

// Creates a VkSurfaceKHR from the CAMetalLayer of the child view returned above.
VkSurfaceKHR createVulkanSurfaceFromChildView(VkInstance instance,
                                              void*      childViewHandle)
{
    NSView*        view  = (__bridge NSView*)childViewHandle;
    CAMetalLayer*  layer = (CAMetalLayer*)[view layer];

    VkMetalSurfaceCreateInfoEXT info{};
    info.sType  = VK_STRUCTURE_TYPE_METAL_SURFACE_CREATE_INFO_EXT;
    info.pLayer = layer;

    VkSurfaceKHR surface = VK_NULL_HANDLE;
    vkCreateMetalSurfaceEXT(instance, &info, nullptr, &surface);
    return surface;
}

// Repositions the child view when the editor is resized.
void resizeMetalChildView(void* childViewHandle,
                          int /*parentHeight_unused*/,
                          int juceX, int juceY,
                          int w,     int h)
{
    NSView* child  = (__bridge NSView*)childViewHandle;
    NSView* parent = child.superview;
    dispatch_async(dispatch_get_main_queue(), ^{
        NSRect frame;
        if (parent && [parent isFlipped]) {
            frame = NSMakeRect(juceX, juceY, w, h);
        } else {
            int parentH = parent ? (int)parent.bounds.size.height : (juceY + h);
            frame = NSMakeRect(juceX, parentH - juceY - h, w, h);
        }
        child.frame = frame;
    });
}

// Removes the child view from its parent and releases the retained handle.
void destroyMetalChildView(void* childViewHandle)
{
    NSView* child = (__bridge_transfer NSView*)childViewHandle;
    [child removeFromSuperview];
}
