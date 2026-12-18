#include "imgio.h"
#include "linux_files.h"
#include <cstring>
#include <climits>
// Opaque GdkPixbuf C API. Link against the host gdk-pixbuf and gobject libraries.
extern "C" {
struct GdkPixbuf;
struct GError;
GdkPixbuf* gdk_pixbuf_new_from_file(const char*, GError**);
GdkPixbuf* gdk_pixbuf_new(int, int, int, int, int);
int gdk_pixbuf_get_width(const GdkPixbuf*);
int gdk_pixbuf_get_height(const GdkPixbuf*);
int gdk_pixbuf_get_rowstride(const GdkPixbuf*);
int gdk_pixbuf_get_n_channels(const GdkPixbuf*);
unsigned char* gdk_pixbuf_get_pixels(const GdkPixbuf*);
int gdk_pixbuf_save(GdkPixbuf*, const char*, const char*, GError**, ...);
void g_object_unref(void*);
}
namespace {
using Image = std::unique_ptr<GdkPixbuf, decltype(&g_object_unref)>;
std::string native_image_path(const char* name) {
    std::string path(name);
    std::replace(path.begin(), path.end(), '\\', '/');
    return path;
}
bool write_image(const char* name, int w, int h, const uint32_t* src, bool jpeg) {
    if (!name || !src || w < 1 || h < 1 || w > INT_MAX / 4) return false;
    Image image(gdk_pixbuf_new(0, !jpeg, 8, w, h), g_object_unref);
    if (!image) return false;
    auto* bytes = gdk_pixbuf_get_pixels(image.get());
    const size_t pitch = gdk_pixbuf_get_rowstride(image.get());
    for (int y = 0; y < h; ++y) {
        auto row = bytes + y * pitch;
        if (!jpeg) std::memcpy(row, src + size_t(y)*w, size_t(w)*4);
        else for (int x = 0; x < w; ++x) std::memcpy(row + 3*x, src + size_t(y)*w+x, 3);
    }
    const auto path = native_image_path(name);
    return jpeg ? gdk_pixbuf_save(image.get(), path.c_str(), "jpeg", nullptr, "quality", "90", nullptr)
                : gdk_pixbuf_save(image.get(), path.c_str(), "png", nullptr, nullptr);
}
}
bool img_load(const char* name, int* w, int* h, std::vector<uint32_t>& out) {
    if (!name || !w || !h) return false;
    Image image(gdk_pixbuf_new_from_file(native_image_path(name).c_str(), nullptr), g_object_unref);
    if (!image) return false;
    int width = gdk_pixbuf_get_width(image.get()), height = gdk_pixbuf_get_height(image.get());
    int channels = gdk_pixbuf_get_n_channels(image.get());
    if (width <= 0 || height <= 0 || (channels != 3 && channels != 4)) return false;
    const auto* src = gdk_pixbuf_get_pixels(image.get());
    size_t pitch = gdk_pixbuf_get_rowstride(image.get());
    out.assign(size_t(width)*height, 0xff000000u);
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x)
        std::memcpy(&out[size_t(y)*width+x], src + y*pitch + size_t(x)*channels, channels);
    *w = width; *h = height;
    return true;
}
bool img_save_png(const char* file, int w, int h, const uint32_t* pixels) { return write_image(file,w,h,pixels,false); }
bool img_save_jpg(const char* file, int w, int h, const uint32_t* pixels) { return write_image(file,w,h,pixels,true); }
