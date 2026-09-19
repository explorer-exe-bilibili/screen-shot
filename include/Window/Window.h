#pragma once

#include <GLFW/glfw3.h>
#include <core/SkPaint.h>
#include <core/SkCanvas.h>
#include <core/SkSurface.h>
#include <skia/gpu/ganesh/GrDirectContext.h>
#include <thread>
#include <atomic>
#include <string>
#include <unordered_map>

#include "Items/button.h"

namespace window{
    enum class WindowType {
        MainWindow,
        TipWindow,
        SettingWindow,
        MaskWindow
    };
    class Window{
    protected:
        GLFWwindow* window=nullptr;
        int width=0, height=0;
        std::string title="";
		sk_sp<SkSurface> surface=nullptr;
		sk_sp<GrDirectContext> grContext=nullptr;
		std::atomic_bool running{ false };
        std::atomic_bool wantVisible{ false };
        std::thread thread;
        WindowType type;
        std::map<std::string, std::unique_ptr<window::Button>> buttons;
        Window()=default;
        Window(WindowType type, int width, int height, const std::string& title);
        void createWindow();
        void resize();
		void mainLoop();
        virtual bool onMouseMove(float x, float y){
            bool result=false;
            for(auto& [name, button]: buttons) result |= button->MouseMove(x, y);
            return result;}
        virtual bool onMouseButton(int button_number, int action, int mods){
            for(auto& [name, button]: buttons) if(button->click(button_number, action)) return true;
            return false;}
        virtual bool onMouseScroll(float xoffset, float yoffset){return false;}
    public:
        virtual ~Window();
		void start();
        void show();
        void hide();
        bool isOpen() const;
        void pollEvents();
        void swapBuffers();
		virtual void onDraw(SkCanvas* canvas) = 0;
        void stop();
        void join();
		void stopAndJoin();
        int getWidth() const { return width; }
        int getHeight() const { return height; }
    private:
        static void mouse_move_callback(GLFWwindow* window, double xpos, double ypos);
        static void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
        static void mouse_scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
        static void size_change_callback(GLFWwindow* window, int width, int height);
    };
    extern std::unordered_map<WindowType, Window*> windows;
}