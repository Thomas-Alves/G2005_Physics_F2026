/*
This project uses the Raylib framework to provide us functionality for math, graphics, GUI, input etc.
See documentation here: https://www.raylib.com/, and examples here: https://www.raylib.com/examples.html
*/

//Lab4 steps for creating halfspace 
//1.define plane as a point on the plane, and a normal vector definging it's orientation 
//2.get relative displacement from any point of the plane to conter of circle 
//3.Dot product relative displacement with normal of plane 
//4.If dot < radiuss then they over lap 

#include "raylib.h"
#include "raymath.h"
#define RAYGUI_IMPLEMENTATION
#include "raygui.h"
#include <vector>
//target fps
const unsigned int TARGET_FPS = 50;

//screen dimentions 
int screenHeight = 800;
int screenWidth = 1200;

// compositon = "has a", Inheritance = "is a"

enum ColliderShape 
{
    CIRCLE, HALFPLANE
};

class Collider 
{
public:
    virtual ColliderShape GetShape() = 0; // pure virtual function or "abstract" function to use polymorphism
    
    virtual void Draw() = 0;
};

class Circle : public Collider
{
public:
    float radius;
    
    ColliderShape GetShape() override 
    {
        return CIRCLE;
    }
};

class HalfPlane : public Collider
{
public:
    Vector2 normal;

    ColliderShape GetShape() override
    {
        return HALFPLANE;
    }

     
};

//bird (class to hold postion and veloctiy state (lab2) 
class PhyscicsBody
{
public:
    Vector2 position = Vector2{ 0, 0 };
    Vector2 velocity = Vector2{ 0, 0 };
    float mass = 1.0f;
    float gravityScale = 1.0f;
    float drag = 0.0f;
    Color color = YELLOW;
    float radius = 10.0f;
    Collider* collider;

};

bool IsOverLappingCicleCircle(PhyscicsBody a, PhyscicsBody b)
{
    Vector2 disp = b.position - a.position;
    float dist = Vector2LengthSqr(disp);// sqr = cheaper then sqroot so we repace from Vector2Length()
    float radA = ((Circle*)a.collider)->radius;
    float radB = ((Circle*)b.collider)->radius;

    float sumRadius = radA + radB;
    return dist < sumRadius * sumRadius; 
}

bool IsOverLappingCirlceHalfPlane(PhyscicsBody circle, PhyscicsBody halfplane)
{
    return false;
}

struct Bounds2D
{
    Bounds2D() : min{ 0,0 }, max{ 0,0 } {}

    Bounds2D(float top, float bottom, float left, float right)
    {
        min = { left, bottom };
        max = { right, top };
    }

    Vector2 min;
    Vector2 max;

    bool Contains(Vector2 point) 
    {
        return point.x >= min.x && point.x <= max.x && point.y >= min.y && point.y <= max.y;
    }
};

// class to contain global properties of physics simulation, and to opertate on them each frame 
class PhysicsSimulation
{
public:
    Bounds2D bounds;
    Vector2 gravity = { 0, 100 }; //Global acceleration due to gravity, in pixels/second/second
    const float FIXED_DELTA_TIME = 1.0f / (float)TARGET_FPS;//fixed delta time veraible for physics simulations


    void CheckCollisions()
    {

        for (int i = 0; i < bodies.size(); i++)
        {
            bodies[i].color = GREEN;
        }
        //updating collisions 
        for (int i = 0; i < bodies.size(); i++)
        {
            for (int j = i + 1; j < bodies.size(); j++)
            {
                PhyscicsBody* bodyA = &bodies[i];
                PhyscicsBody* bodyB = &bodies[j];

                bool isOverLapping = false;

                //Cirlce-Cirlce collision
                //Circle A, Circle b
                if (bodyA->collider->GetShape() == CIRCLE && bodyB->collider->GetShape() == CIRCLE)
                {
                    isOverLapping = IsOverLappingCicleCircle(*bodyA, *bodyB);
                    
                
                }
                else if (bodyA->collider->GetShape() == CIRCLE && bodyB->collider->GetShape() == HALFPLANE)
                { //cirlce- halfplane collision
                    isOverLapping = IsOverLappingCirlceHalfPlane(*bodyA, *bodyB);

                }
                else if (bodyA->collider->GetShape() == CIRCLE && bodyB->collider->GetShape() == HALFPLANE)
                {
                    isOverLapping = IsOverLappingCirlceHalfPlane(*bodyB, *bodyA);

                }

                if (isOverLapping) 
                {
                    bodies[i].color = RED;
                    bodies[j].color = RED;
                }

            }
        }
    }


    void Update() 
    {
        //updating positions 
        for (int i = 0; i < bodies.size(); i++)
        {
            //PhyscicsBody body = bodies[i];
            //velocity is defind in pixels/seconds (we need pixels/frame)
            bodies[i].position += bodies[i].velocity * FIXED_DELTA_TIME;
            //acceleration is change in velocity over time, gravity is our acceleration in pixels/sec/sec (px/sec^2
            bodies[i].velocity += gravity * bodies[i].gravityScale *  FIXED_DELTA_TIME;

            //apply drag to counteract velocity
            bodies[i].velocity *= 1.0f - (bodies[i].drag * FIXED_DELTA_TIME);

        }
       
        CheckCollisions();

    }

    void Draw() 
    {
        for (int i = 0; i < bodies.size(); i++)
        {
            // Todo 
        }
  
    }

    void Add(PhyscicsBody body) {

        bodies.push_back(body);

    }
    
    void ClearOutOfBounds() 
    {
        for (auto it = bodies.begin(); it != bodies.end();)
        {
            if (!bounds.Contains(it->position)) 
            {
                it = bodies.erase(it);
            }

            if (it != bodies.end()) 
            {
                it++;
            }
        }
    }

private:
    std::vector<PhyscicsBody> bodies; // a contatianer for all PhysicsBody in the simulation
};

//PhyscicsBody bird;// = { Vector2{-1000, -1000}, Vector2{0,0} };
 PhysicsSimulation sim;
 float margin = 0;
 
 
 //launch, speed, angle
 Vector2 launchPosition;
 float launchSpeed = 100.0f;
 float launchAngle = 0.0f;
 float LaunchAngleAdjustmentSpeed = 50.0f;
 float spawnDrag = 0.0f; // damping value to aply physics objects velocities 
 float SpawnRadius = 10.0f;


int main()
{
    
    sim.bounds = Bounds2D(screenHeight + margin, (float)0 - margin,  0 - margin, screenWidth + margin);

    InitWindow(screenWidth, screenHeight," lab 1- game2005");
    SetTargetFPS(TARGET_FPS);
    //birdPosition = { 30, (float)(screenHeight - 50) };
    
    launchPosition = { 30, (float)(screenHeight - 50) };
    
    PhyscicsBody target;
    target.radius = 50;
    target.position = { 900, (float)screenHeight - 200};
    target.gravityScale = 00.0f;
    sim.Add(target);
    

    while (!WindowShouldClose())
    {

        BeginDrawing();
        ClearBackground(SKYBLUE);
        DrawText("Thomas Alves ID:101422210", 10, 780, 15, BLACK);


        
        DrawRectangle(0, 0, 400, 600, Color{ 0, 0, 0, 50 });

        GuiSlider(Rectangle{ 100, 5, 100, 20 }, "launchSpeed", TextFormat("%.2f", launchSpeed), &launchSpeed, 1, 1000);
        GuiSlider(Rectangle{ 100, 30, 100, 20 }, "launchAngle", TextFormat("%.2f", launchAngle), &launchAngle, -90, 0);
        GuiSlider(Rectangle{ 100, 60, 100, 20 }, "gravity", TextFormat("%.2f", sim.gravity.y), &sim.gravity.y, 0, 200);
        GuiSlider(Rectangle{ 100, 90, 100, 20 }, "drag", TextFormat("%.2f", spawnDrag), &spawnDrag, 0, 1);
        GuiSlider(Rectangle{ 100, 120, 100, 20 }, "Radius", TextFormat("%.2f", SpawnRadius), &SpawnRadius, 2, 50);
        

        if (IsKeyDown(KEY_UP)) {
            launchPosition.y -= LaunchAngleAdjustmentSpeed * GetFrameTime();

        } if (IsKeyDown(KEY_DOWN)) {
            launchPosition.y += LaunchAngleAdjustmentSpeed * GetFrameTime();
        }

        Vector2 velocityPreview = { cosf(launchAngle * DEG2RAD) * launchSpeed, sinf(launchAngle * DEG2RAD) * launchSpeed }; // use speed and angle 
        DrawCircleV(launchPosition, 10, RED);
        DrawLineEx(launchPosition, launchPosition + velocityPreview, 2, RED);

        //lab2 stuff
        if (IsKeyPressed(KEY_SPACE)) 
        {
            PhyscicsBody birdToLaunch;
            birdToLaunch.color = YELLOW;
            birdToLaunch.radius = SpawnRadius;
            birdToLaunch.position = launchPosition;
            birdToLaunch.velocity = velocityPreview;
            birdToLaunch.drag = spawnDrag;

            sim.Add(birdToLaunch);
        }

        sim.Update();
        sim.Draw();
        
        sim.ClearOutOfBounds();
            

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
