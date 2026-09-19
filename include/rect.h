#pragma once

#include <core/SkPoint.h>
#include <core/SkRect.h>
#include <string>

namespace core {
    class Point {
        float x=0, y=0;
        bool isRatio = false;
        int windowWidth = 0;
        int windowHeight = 0;
    public:
        Point(float x, float y, bool isRatio = false) : x(x), y(y), isRatio(isRatio) {}
        Point() {}
        operator SkPoint() const { 
            if(isRatio) {
                return SkPoint::Make(x * windowWidth, y * windowHeight);
            } else {
                return SkPoint::Make(x, y);
            }
        }
        void resize(int w, int h) {
            windowWidth = w;
            windowHeight = h;
        }
        void setRatio(bool ratio) {
            isRatio = ratio;
        }
        void setPosition(float x, float y) {
            this->x = x;
            this->y = y;
        }
        float getOX() const { return x; }
        float getOY() const { return y; }
        float getX() const { return isRatio ? x * windowWidth : x; }
        float getY() const { return isRatio ? y * windowHeight : y; }
        std::string toString() const {
            return "Point(" + std::to_string(getX()) + ", " + std::to_string(getY()) + ")";
        }
    };
    class Rect {
    public:
        Point p1, p2;
        Rect(float x, float y, float width, float height, bool isRatio = false) : p1(x, y, isRatio), p2(x + width, y + height, isRatio) {}
        Rect(const Point& p1, const Point& p2) : p1(p1), p2(p2) {}
        Rect(){}

        virtual bool contains(float px, float py) const {
            return px >= p1.getX() && px <= p2.getX() && py >= p1.getY() && py <= p2.getY();
        }
        virtual void resize(int w, int h) {
            p1.resize(w, h);
            p2.resize(w, h);
        }
        virtual void setRatio(bool ratio) {
            p1.setRatio(ratio);
            p2.setRatio(ratio);
        }
        virtual void setPosition(float x, float y, float width, float height) {
            p1.setPosition(x, y);
            p2.setPosition(x + width, y + height);
        }
        virtual void setWH(float width, float height) {
            p2.setPosition(p1.getOX() + width, p1.getOY() + height);
        }
        virtual void setX(float x) {
            float width = getWidth();
            p1.setPosition(x, p1.getOY());
            p2.setPosition(x + width, p2.getOY());
        }
        virtual void setY(float y) {
            float height = getHeight();
            p1.setPosition(p1.getOX(), y);
            p2.setPosition(p2.getOX(), y + height);
        }
        virtual void setEX(float ex) {
            p2.setPosition(ex, p2.getOY());
        }
        virtual void setEY(float ey) {
            p2.setPosition(p2.getOX(), ey);
        }
        virtual void setStartPoint(const Point& p) {
            float width = getWidth();
            float height = getHeight();
            p1 = p;
            p2.setPosition(p.getOX() + width, p.getOY() + height);
        }
        virtual void setEndPoint(const Point& p) {
            p2 = p;
        }
        virtual void setWidth(float width) {
            p2.setPosition(p1.getOX() + width, p2.getOY());
        }
        virtual void setHeight(float height) {
            p2.setPosition(p2.getOX(), p1.getOY() + height);
        }
        virtual float getX() const { return p1.getX(); }
        virtual float getY() const { return p1.getY(); }
        virtual float getEX() const { return p2.getX(); }
        virtual float getEY() const { return p2.getY(); }
        virtual float getWidth() const { return p2.getX() - p1.getX(); }
        virtual float getHeight() const { return p2.getY() - p1.getY(); }
        virtual float getOX() const {return p1.getOX();}
        virtual float getOY() const {return p1.getOY();}
        virtual float getOEX() const {return p2.getOX();}
        virtual float getOEY() const {return p2.getOY();}
        virtual operator SkRect() const {
            return SkRect::MakeLTRB(p1.getX(), p1.getY(), p2.getX(), p2.getY());
        }
        virtual std::string toString() const {
            return "Rect(" + std::to_string(getX()) + ", " + std::to_string(getY()) + ", " + std::to_string(getEX()) + ", " + std::to_string(getEY()) + ")";
        }
    };
    class SubRect: public Rect {
    public:
        Point p1, p2;
        Rect* parent;
        bool isRatio = false;
        int windowWidth = 0;
        int windowHeight = 0;
        SubRect(Rect* parent, float x, float y, float width, float height, bool isRatio = false) : parent(parent), p1(x, y, isRatio), p2(x + width, y + height, isRatio), isRatio(isRatio) {}
        bool contains(float px, float py) const {
            return px >= p1.getX() && px <= p2.getX() && py >= p1.getY() && py <= p2.getY() && parent->contains(px, py);
        }
        void resize(int w, int h) override{
            p1.resize(w, h);
            p2.resize(w, h);
            windowWidth = w;
            windowHeight = h;
        }
        void setRatio(bool ratio) override{
            p1.setRatio(ratio);
            p2.setRatio(ratio);
            isRatio = ratio;
        }
        void setPosition(float x, float y, float width, float height) override{
            p1.setPosition(x, y);
            p2.setPosition(x + width, y + height);
        }
        void setWH(float width, float height) override {
            p2.setPosition(p1.getOX() + width, p1.getOY() + height);
        }
        float getX() const override { 
            if(!parent) return 0;
                if(isRatio) {
                    return parent->getWidth() * p1.getOX() + parent->getX();
                }
                return parent->getX() + p1.getOX();
            }
        float getY() const { 
            if(!parent) return 0;
                if(isRatio) {
                    return parent->getHeight() * p1.getOY() + parent->getY();
                }
                return parent->getY() + p1.getOY();
            }
        float getEX() const { 
            if(!parent) return 0;
            if(isRatio) {
                return parent->getWidth() * (p2.getOX()-p1.getOX()) + parent->getX();
            }
            return parent->getX() + p2.getOX();
        }
        float getEY() const override { 
            if(!parent) return 0;
            if(isRatio) {
                return parent->getHeight()*(p2.getOY()-p1.getOY())+parent->getY();
            }
            return parent->getY() + p2.getOY();
        }
        float getWidth() const override { return getEX() - getX(); }
        float getHeight() const override { return getEY() - getY();}
        operator SkRect() const override{
            return SkRect::MakeLTRB(getX(), getY(), getEX(), getEY());
        }
        std::string toString() const override {
            return "SubRect(" + std::to_string(getX()) + ", " + std::to_string(getY()) + ", " + std::to_string(getEX()) + ", " + std::to_string(getEY()) + ")";
        }
    };
}