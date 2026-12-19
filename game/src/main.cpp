/*
This project uses the Raylib framework to provide us functionality for math, graphics, GUI, input etc.
See documentation here: https://www.raylib.com/, and examples here: https://www.raylib.com/examples.html
*/

//Lab4 steps for creating halfspace 
//1.define plane as a point on the plane, and a normal vector definging it's orientation 
//2.get relative displacement from any point of the plane to conter of circle 
//3.Dot product relative displacement with normal of plane 
//4.If dot < radiuss then they over lap 


//pointers ex: func(body* a, body* b){   a->position b->position} (they refer to the object not copy all the data) 
//referances ex: func(body a, body b){  a.position b.postion} (they copy all of the data and my a new object) 


//lab 6 and ungraded lab code list: 
//applying friction in the code 
//1. objects have mass
//2. we can calculate net forces on each object each frame 
//3. detect collosion, to know when to apply friction, and calculate a normal vector between surfaces 
//4. determine coefficient of friction between objects
//5. determine normal force between objects e.g: to oppose gravity (so we can do mass  * acceleration due to gravity)
//6. determine relative motion between objects. Dynamic friction only applies in opposition to this motion.
//   Static friction applies in opposition to force along the normal plane when objects are NOT moving relative to each other 
//   in tha plane. 
//7. use friction equation to determine magnitude of friction force(not direction) FrictionCoefficient * Fnoramal
//8. the direction of friction force opposes relative velocity 
//9. Combine direction of friction with magnitude, add it as a force to the net force of each object
//10. Use net force acting on each object to determine any acceleration 

//AABB = axis allined bounding box (doesnt rotate) 
/*
    topleft = postion - width / 2, height / 2
    bottomrigth = position + width / 2 , height / 2

    -find if they overlap x AND y       these overlap on x if (AABB2-min.x > AABB1-min.x && AABB2-min.x < AABB1-max.x) ||
    -detection = overlap                                       AABB2-max.x > AABB1-max.x && AABB2-min.x< AABB1-max.x)
                   AABB2-min.x|--------------------|AABB-max.x
    AABB1-min.x |-----------------| AABB1-max.x                      (using same techneic for Y)
                               ^(COMPARE)
   AABB1-min.x = position.x - width/2
   AABB1-max.x = position.x + width/2               (id overlapX && overlapY then colliding)
   AABB2-min.x = position.x - width/2
   AABB2-max.x = position.x + width/2

   overlapx = AABB2min.x - AABB1-max.x 
   (positve when AABB2xmin is to the left of AABB1xmax) 
   if overlapX is negative then no overlap and or if overlapX > width then no overlap

   If(overlapX < width && overlapX > 0) then colliding

   ------------------------------------------------------------
   circle - AABB 

   CirlceCenter is inside AABB bounds then they collide
   clampedPos = Clamp(CirlceCenter, AABBmin, AABBmax)
  
*/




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
    CIRCLE, HALFPLANE, BLOCK
};

enum BirdType
{
    CIRCLE_BIRD, BLOCK_BIRD
};

//bird (class to hold postion and veloctiy state (lab2) 
class PhyscicsBody
{
public:
    Vector2 position = Vector2{ 0, 0 };
    Vector2 velocity = Vector2{ 0, 0 };
    float stickiness = 0.5f; // combined with stickiness of other object to determine coefficent of frictions 
    float mass = 1.0f;
    float gravityScale = 1.0f;
    float drag = 0.0f;
    float bounciness = 0.75f;//combined with other object to determine coefficient of restitution
    Color color = RED;
    float radius = 10.0f;
    float width = 50.0;
    float height = 100.0;
    bool isStatic = false;
    Vector2 netForce = Vector2{ 0, 0 };//current net force acting on this object, should be reset to 0 between frames


//pure virtual funcitons have a declaration without definition "not complete becasye of abract funcitons) 
virtual ColliderShape GetShape() = 0; // pure virtual function or "abstract" function to use polymorphism
virtual void Draw() = 0; // inheriting classes must implement this function 

void ApplyImpluse(Vector2 impulse)
{//momentum = mass * velocity, change in momentum is impulse so velocity = impulse/mass 
    velocity += impulse / mass;
}


};


class AABB : public PhyscicsBody {


    ColliderShape GetShape() {
        return BLOCK;
    }

    void Draw() override
    {
        DrawRectangle(position.x - width / 2 , position.y - height / 2, width, height, color);

        DrawLineEx(position, position + velocity, 1, RED);
    }

};



class Circle : public PhyscicsBody
{
public:
    float radius;

    ColliderShape GetShape() override
    {
        return CIRCLE;
    }

    void Draw() override
    {
        DrawCircleV(position, radius, color);
        DrawLineEx(position, position + velocity, 1, RED);//drawing the velocity vector in red 

    }
};

class CirclePig : public PhyscicsBody
{
public:
    float radius;
    float pigToughness;

    ColliderShape GetShape() override
    {
        return CIRCLE;
    }

    void Draw() override
    {
        DrawCircleV(position, radius, color);
        DrawLineEx(position, position + velocity, 1, RED);//drawing the velocity vector in red 

    }
};

class HalfPlane : public PhyscicsBody
{
public:
    Vector2 GetNormal()
    {
        return normal;
    }

    void setOrientation(float angleDegrees)
    {
        Vector2 baseNormal = { 0, -1 };
        normal = Vector2Rotate(baseNormal, angleDegrees * DEG2RAD);

    }

    ColliderShape GetShape() override
    {
        return HALFPLANE;
    }

    void Draw() override
    {
        Vector2 perpendicular = Vector2Rotate(normal, 90.0f * DEG2RAD);//rotate normal for the perpendicular line 
        DrawLineEx(position - perpendicular * 10000, position + perpendicular * 10000, 2, color);// draws line both wasy from an arbitrary point <- ^ ->
        DrawLineEx(position, position + normal * 50, 1, color);// draws normal vector 
    }
private:
    Vector2 normal = { 0, -1 }; // must be normalized or other math thats assumes this will break
};

bool AABBAABB(AABB* aabb1, AABB* aabb2) {

    float aabb1MinX = aabb1->position.x - aabb1->width / 2;
    float aabb1MaxX = aabb1->position.x + aabb1->width / 2;
    float aabb1MinY = aabb1->position.y - aabb1->height / 2;        // mina and max positions for the y and x of the aabb1
    float aabb1MaxY = aabb1->position.y + aabb1->height / 2;

    float aabb2MinX = aabb2->position.x - aabb2->width / 2;
    float aabb2MaxX = aabb2->position.x + aabb2->width / 2;       // min and max positions for the x and y of the aabb2
    float aabb2MinY = aabb2->position.y - aabb2->height / 2;
    float aabb2MaxY = aabb2->position.y + aabb2->height / 2;
    
    //getting the overlap for x and y 
    float overlapX = fminf(aabb1MaxX, aabb2MaxX) - fmaxf(aabb1MinX, aabb2MinX);
    float overlapY = fminf(aabb1MaxY, aabb2MaxY) - fmaxf(aabb1MinY, aabb2MinY);

    
    //if overlapX or overlapY os 0 or less then this function is false
    if (overlapX <= 0 || overlapY <= 0) 
    {
        return false;
    }

    Vector2 normal = { 0,0 };//creating normal vector 

    if (overlapX < overlapY)// if overlap is less then overlap y then the normal is on the x if not then its on the y
    {
        normal.x = (aabb2->position.x > aabb1->position.x) ? 1.0f : -1.0f;
    }
    else 
    {
        normal.y = (aabb2->position.y > aabb1->position.y) ? 1.0f : -1.0f;
    }

    float overlap = (overlapX < overlapY) ? overlapX : overlapY;  // gets the smallest overlap of the two for it to be in our overlap variable
    Vector2 mtv = normal * overlap; // creating our mtv vector 

    float inverseMass1 = aabb1->isStatic ? 0.0f : 1.0f / aabb1->mass;// gets our inverse mass for calculating how mush an object should be move depending on its mass
    float inverseMass2 = aabb2->isStatic ? 0.0f : 1.0f / aabb2->mass;// also helps for our static mass not to move on impact (bottom blocks)

    float inverseMassSum = inverseMass1 + inverseMass2;// sum of the inverse mass 

    if (inverseMassSum > 0)// if the sum of the inverse mass is greater then 0 then it sets both blocks there position away from eachother with there mass included 
    {
        aabb1->position -= mtv * (inverseMass1 / inverseMassSum);
        aabb2->position += mtv * (inverseMass2 / inverseMassSum);
    }

    Vector2 relVelocity = aabb2->velocity - aabb1->velocity; // relative velocity vector 

    float velAlongNormal = Vector2DotProduct(relVelocity, normal); // using dot product to get our velocity along the desired normal 
    
    // if the objects are moving towards eachothr and there not a static mass 
    if (velAlongNormal < 0 && inverseMassSum > 0)
    {
        float rest = (aabb1->bounciness * aabb2->bounciness);// calculates our restition (bounciness of the objects)

        float impluse = (1 + rest) * velAlongNormal / inverseMassSum;// create the impulse variable for checing how strong things are for the collision to bounce off 
        //impuse for both objects 
        Vector2 impulseA = normal * impluse;
        Vector2 impulseB = normal * -impluse;
        //if there not a static object then apply the impuls to the object 
        if (!aabb1->isStatic)
        {
            aabb1->ApplyImpluse(impulseA);
        }

        if (!aabb2->isStatic)
        {
            aabb2->ApplyImpluse(impulseB);
        }
    }
    /*bool overlapX = aabb1MinX < aabb2MaxX && aabb1MaxX > aabb2MinX;

    bool overlapY = aabb1MinY < aabb2MaxY && aabb1MaxY > aabb2MinY;*/
     return true;
}


bool ResolveCollisionAABBCircle(AABB* aabb, Circle* circle)
{
   // gets the min and max for the aabb obect 
    float minX = aabb->position.x - aabb->width / 2;
    float maxX = aabb->position.x + aabb->width / 2;
    float minY = aabb->position.y - aabb->height / 2;
    float maxY = aabb->position.y + aabb->height / 2;

    // gets the closet point on the block to the circles center using clamp 
    Vector2 closestPoint =
    { //clampedPos = Clamp(CirlceCenter, AABBmin, AABBmax)
        Clamp(circle->position.x, minX, maxX),
        Clamp(circle->position.y, minY, maxY)
    };

    //gets displacement and the distance of the aabb - cirlce 
    Vector2 displacement = circle->position - closestPoint;
    float distance = Vector2Length(displacement);

    
    if (distance >= circle->radius)// if the distance grater than or = to the radius then return false
    {
        return false;
    }
    // varibles for the normal and overlap of the collisions and object
    Vector2 normal = { 0, 0 };
    float overlap = 0.0f;

    // if the distance is greater the 0 (if the circle is outside the block)
    if (distance > 0)
    {// get the normal and the overlap 
        normal = displacement / distance;
        overlap = circle->radius - distance;
    }
    else// if its inside 
    {
       // get the distance of each postion on the block 
        float leftDistance = circle->position.x - minX;
        float rightDistance = maxX - circle->position.x;
        float topDistance = circle->position.y - minY;
        float bottomDistance = maxY - circle->position.y;
        // almost always goiung to be the left side of the block so I just set deualt smallest distance to the left
        float smallestDistance = leftDistance;
        // so normal is to the left as well by defualt 
        normal = { -1, 0 };
        //checks weather its on the right if it is then we use those veriables instead (same goes for the over if statements)
        if (rightDistance < smallestDistance)
        {
            smallestDistance = rightDistance;
            normal = { 1, 0 };
        }

        if (topDistance < smallestDistance)
        {
            smallestDistance = topDistance;
            normal = { 0, -1 };
        }

        if (bottomDistance < smallestDistance)
        {
            smallestDistance = bottomDistance;
            normal = { 0, 1 };
        }
        // get our overlap 
        overlap = circle->radius + smallestDistance;
    }

    // get our mtv 
    Vector2 mtv = normal * overlap;

    //getting the inverse for our aabb and circle 
    float inverseMassA = aabb->isStatic ? 0.0f : 1.0f / aabb->mass;
    float inverseMassB = circle->isStatic ? 0.0f : 1.0f / circle->mass;

    float inverseMassSum = inverseMassA + inverseMassB;// sum of our inverse 

   // if the inverse sum is greater then 0( if one object is static) then moves them  
    if (inverseMassSum > 0)
    {
        aabb->position -= mtv * (inverseMassA / inverseMassSum);
        circle->position += mtv * (inverseMassB / inverseMassSum);
    }

    //realative velocity of the circle and aabb 
    Vector2 relativeVelocity = circle->velocity - aabb->velocity;
    // our velocity along the normal(velocty of the dircetion we want) using the dot  prduct of relvelo and normal 
    float velocityAlongNormal = Vector2DotProduct(relativeVelocity, normal);

   // if the VAN < 0 and both are not static then we can apply imuple
    if (velocityAlongNormal < 0 && inverseMassSum > 0)
    {
        float restitution = aabb->bounciness * circle->bounciness;// gets our bounciness from both and creates our rest variable

        // gets the strength of how much they should move away from eachother 
        float impulseMagnitude = -(1.0f + restitution) * velocityAlongNormal / inverseMassSum; 

        Vector2 impulse = normal * impulseMagnitude; //gets the impules for both objects 
        //if they are not static then apply impulse 
        if (!aabb->isStatic)
        {
            aabb->ApplyImpluse(impulse * -1.0f);
        }
        //if they are not static then apply impulse 
        if (!circle->isStatic)
        {
            circle->ApplyImpluse(impulse);
        }    
    }

    return true;
}


bool ResolveCollisionCircleCircle(Circle* a, Circle* b)
{
    Vector2 disp = b->position - a->position;
    float dist = Vector2Length(disp);
    Vector2 normal = disp / dist;// points from a to be (relative to a)     (b) <---- (a)

    float radA = a->radius;
    float radB = b->radius;

    float sumRadius = radA + radB;
    
    float overLap = sumRadius - dist;// if dist < sumRadius then overlap is positve and we are overlapping
    if (overLap > 0) 
    {//mtv = min translation vector is the shortest vector we could move these circles so they do not overlap anymore 
        Vector2 mtv = disp / dist * overLap;
        b->position += mtv * 0.5;//* 0.5 = divide by 2
        //a->position += mtv * -1.0f;   // what I thought of first before very simple explanation lol
        a->position -= mtv * 0.5;
        

        //collision 
        Vector2 relativeVelocityAtoB = b->velocity - a->velocity;
        float velocityAlongNormal = Vector2DotProduct(relativeVelocityAtoB, normal);
        if (velocityAlongNormal < 0)  // b is approching a 
        {
            float coefficientRestitution = a->bounciness * b->bounciness;// combined makes the coefficient of restitution

            float impluse = (1 + coefficientRestitution) * velocityAlongNormal * a->mass * b->mass / (a->mass + b->mass);

            Vector2 impulseA = normal * impluse;
            Vector2 impulseB = normal * -impluse;

            a->ApplyImpluse(impulseA);
            b->ApplyImpluse(impulseB);

            //float velocityChangeRequired = -velocityAlongNormal * (1 + coefficientRestitution);
            //float velocotyAlongtheNormalFinal = -velocotyAlongtheNormalFinal * coefficientRestitution;
        }
    }

    return overLap > 0;
}

bool IsOverLappingCicleCircle(Circle* a, Circle* b)
{
    Vector2 disp = b->position - a->position;
    float distSqr = Vector2LengthSqr(disp);// sqr = cheaper then sqroot so we repace from Vector2Length()
    float radA = a->radius;
    float radB = b->radius;

    float sumRadius = radA + radB;
    return distSqr <= sumRadius * sumRadius; 
}

bool ResolveCollisionCirlceHalfPlane(Circle* circle, HalfPlane* halfplane)
{
    Vector2 displacement = circle->position - halfplane->position;// from arbitrary point on the plan to the circle center
    float distance = Vector2DotProduct(displacement, halfplane->GetNormal());

    //radius - dot is the same as radis - distance, telling us how much overlap. If overlap > 0, we should move 
    float overlap = circle->radius - distance;

    if (overlap >= 0) // collision
    {
        //tramslate the circle by mtv 
        Vector2 mtv = halfplane->GetNormal() * overlap;
        circle->position += mtv;

        
        //float forceOfGravityPerpendicular = 
        //Vector2 contactPoint = circle->position - halfplane->GetNormal() * circle->radius;
        


        //apply normal force 
        float netForceDotNormal = Vector2DotProduct(circle->netForce, halfplane->GetNormal());
        //net force pushing circleing to the surface
        Vector2 netForceProjectedOntoNormal = halfplane->GetNormal() * netForceDotNormal; // < Cant do netForceDotNormal * helfPlane->GetNormal(); 
        //the normal force stopping the circle from accelerating into the surface         // because nobody defined it in reverse lol but can change by 
        Vector2 normalForce = netForceProjectedOntoNormal * -1.0f;                        // going into raymath.h ans maiking it
        circle->netForce += normalForce; // adding to the net forces 

        //draw normal vector on surface
        DrawLineEx(circle->position, circle->position + normalForce, 4, GREEN); 

        //apply friction force

        //1. determine coefficient of friction between objects 
        float coefficientFriction = circle->stickiness * halfplane->stickiness;

        //2. use friction equation to determine magnitude of friciton force (not direction) FrictionCoefficient * Fnoramal
        float frictionMagnitude = coefficientFriction * Vector2Length(normalForce);

        //3 determine relative velocity or force between objects dynamic friction only applys in opposition to this velocity 
        Vector2 relativeVelocityCircleHalfplane = circle->velocity - halfplane->velocity;

        //4. the direction of friction force opposes relative velocity along the plane
        Vector2 velocityInNormalDirection = halfplane->GetNormal() * Vector2DotProduct(relativeVelocityCircleHalfplane, halfplane->GetNormal());
        Vector2 velocityAlongPlaneSurface = relativeVelocityCircleHalfplane - velocityInNormalDirection;

        //5. combine direction of friction with magnitude, add it as a force to the net force of each object 
        Vector2 frictionForce = Vector2Normalize(velocityAlongPlaneSurface) * -1 * frictionMagnitude;
        circle->netForce += frictionForce;
        //TODO: friction force should only apply enought to zero out accelaeration aloing this axis, not increase its magnitude
        //limit the magnitude of friction force to the emagnitude of all net forces in the same axis as friction 


        DrawLineEx(circle->position, circle->position + frictionForce, 4, ORANGE);

    }
   
    return overlap >= 0;

}

bool IsOverLappingCirlceHalfPlane(Circle* circle, HalfPlane* halfplane)
{
//Lab4 things for creating halfspace 
//1.define plane as a point on the plane, and a normal vector definging it's orientation 
//2.get relative displacement from any point of the plane to conter of circle 
//3.Dot product relative displacement with normal of plane 
//4.If dot < radiuss then they over lap 

    Vector2 displacement = circle->position - halfplane->position;// from arbitrary point on the plan to the circle center
    float dot = Vector2DotProduct(displacement, halfplane->GetNormal());
    return(dot <= circle->radius);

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


    void CheckResolveCollisions()
    {

        for (int i = 0; i < bodies.size(); i++)
        {//x-> is short for (*x) .a
         //* before a pointer dereferances it, getting the actual object it refers too 
            //(*bodies[i]).color = GREEN;
            //bodies[i]->color = GREEN;
        }
        //updating collisions 
        for (int i = 0; i < bodies.size(); i++)
        {
            for (int j = i + 1; j < bodies.size(); j++)
            {
                PhyscicsBody* bodyA = bodies[i];
                PhyscicsBody* bodyB = bodies[j];

                bool isOverLapping = false;

                //Cirlce-Cirlce collision
                //Circle A, Circle b
                if (bodyA->GetShape() == CIRCLE && bodyB->GetShape() == CIRCLE)
                {
                    isOverLapping = ResolveCollisionCircleCircle((Circle*)bodyA, (Circle*)bodyB);


                }
                else if (bodyA->GetShape() == CIRCLE && bodyB->GetShape() == HALFPLANE)
                { //cirlce- halfplane collision
                    isOverLapping = ResolveCollisionCirlceHalfPlane((Circle*)bodyA, (HalfPlane*)bodyB);

                }
                else if (bodyA->GetShape() == HALFPLANE && bodyB->GetShape() == CIRCLE)
                {
                    isOverLapping = ResolveCollisionCirlceHalfPlane((Circle*)bodyB, (HalfPlane*)bodyA);

                }
                else if (bodyA->GetShape() == BLOCK && bodyB->GetShape() == BLOCK) 
                {
                    isOverLapping = AABBAABB((AABB*)bodyA, (AABB*)bodyB);

                    
                }
                else if (bodyA->GetShape() == BLOCK && bodyB->GetShape() == CIRCLE)// block - cicle 
                {
                    isOverLapping = ResolveCollisionAABBCircle((AABB*)bodyA, (Circle*)bodyB);

                }
                else if (bodyA->GetShape() == CIRCLE && bodyB->GetShape() == BLOCK)//cirlce - block
                {
                    isOverLapping = ResolveCollisionAABBCircle((AABB*)bodyB, (Circle*)bodyA);

                }
               
                if (isOverLapping) 
                {
                    /*bodyA->color = RED;
                    bodyB->color = RED;*/
                }

            }
        }
    }

    void ApplyAcceleration()
    {
        //3. updating positions with kinematics, use net force to determine acceleration to apply this frame 
        for (int i = 0; i < bodies.size(); i++)
        {
            //apply drag to counteract velocity
            bodies[i]->velocity *= 1.0f - (bodies[i]->drag * FIXED_DELTA_TIME);

            //PhyscicsBody body = bodies[i];
            //velocity is defind in pixels/seconds (we need pixels/frame)
            bodies[i]->position += bodies[i]->velocity * FIXED_DELTA_TIME;
            //acceleration is change in velocity over time, gravity is our acceleration in pixels/sec/sec (px/sec^2
        }

    }

    void Update() // decoloration + definition
    {
        //every frame 
        //// 1.reset net force variable every frame for all objects 
        // 2. update position accoding to velocity 
        // 3. resolve collisions and apply mtv to solid objects, apply forces ex: gravity, normal, friction
        //4. apply acceleration from net forces

        //1.
        for (int i = 0; i < bodies.size(); i++) 
        {
            bodies[i]->netForce = Vector2{ 0, 0 };

            Vector2 forceOfGravity = gravity * bodies[i]->mass * bodies[i]->gravityScale;// dont need gravity scale here just here n case we want to use it 
            bodies[i]->netForce += forceOfGravity;
            //drawing the gravity vector 
            DrawLineEx(bodies[i]->position, bodies[i]->position + forceOfGravity, 4, PURPLE);

        }
        // 2. this is respinsible for the collisions detection and response, applying forces that depends on collision ex: friction/normal forces
        CheckResolveCollisions();

        //3. updating positions with kinematics, 
        for (int i = 0; i < bodies.size(); i++)
        {

            //Todo: use net force to determine change in veleocity, not just gravity 
            //bodies[i]->velocity += gravity * bodies[i]->gravityScale *  FIXED_DELTA_TIME;
            bodies[i]->velocity += bodies[i]->netForce / bodies[i]->mass * FIXED_DELTA_TIME;


        }

      
        
        // 4. use net force to determine acceleration to apply this frame
        ApplyAcceleration();
    }

    

    void Draw() 
    {
        for (int i = 0; i < bodies.size(); i++)
        {
            bodies[i]->Draw();// use the polymorphic Draw funcition
        }
  
    }

    void Add(PhyscicsBody* body) {

        bodies.push_back(body);

    }

    
    
    void ClearOutOfBounds() 
    {
        for (auto it = bodies.begin(); it != bodies.end();)
        {
            // it is a "iterator" which points to a element in the array.
            // to access the element, dereferance the iterator with *it
            // the element itself is a pointer, so to access position, we need to dereference that too 
            // hence (*it)->position, which is short for (*(*it)).position
            if (!bounds.Contains((*it)->position)) 
            {   //if we don't delete before erasing the pointer, we leak memory
                delete* it;// delete object the pointer points to 
                //(delete is used on pointers, we dereferance iterator to get to the pointer to delete)
                it = bodies.erase(it);
            }

            if (it != bodies.end()) 
            {
                it++;
            }
        }
    }

private:
    std::vector<PhyscicsBody*> bodies; // a contatianer for all PhysicsBody in the simulation
};

PhyscicsBody* CreateBird(BirdType type, Vector2 position) // creating the birds to shoot in the sim 
{
    if (type == CIRCLE_BIRD)
    {
        Circle* bird = new Circle();// creating bird for launching
        bird->position = position;
        bird->radius = 15;
        bird->mass = 1.0f;
        bird->color = RED;
        bird->gravityScale = 1.0f;
        bird->bounciness = 0.75f;

        return bird;
    }
    else
    {
        AABB* bird = new AABB();// creating block bird for launching
        bird->position = position;
        bird->width = 30;
        bird->height = 30;
        bird->mass = 2.0f;
        bird->color = BLUE;
        bird->gravityScale = 1.0f;
        bird->bounciness = 0.75f;

        return bird;
    }
}

bool IsMouseOverBird(PhyscicsBody* bird, Vector2 mousePosition)// checks for if mouse is over the cirlce bird or the block for it to be able to drag it 
{
    if (bird->GetShape() == CIRCLE)// if its the circle 
    {
        Circle* circle = (Circle*)bird;

        return CheckCollisionPointCircle(mousePosition, circle->position,circle->radius);
    }
    else// if its the block 
    {
        AABB* block = (AABB*)bird;
        Rectangle birdRectangle = {block->position.x - block->width / 2,block->position.y - block->height / 2, block->width, block->height};


        return CheckCollisionPointRec(mousePosition, birdRectangle);
    }
}
//PhyscicsBody bird;// = { Vector2{-1000, -1000}, Vector2{0,0} };
 PhysicsSimulation sim;
 float margin = 0;
 
 //launch, speed, angle
 Vector2 launchPosition = { 150, 600 };
 float launchSpeed = 100.0f;
 float launchAngle = 0.0f;
 float LaunchAngleAdjustmentSpeed = 50.0f;
 float spawnDrag = 0.0f; // damping value to aply physics objects velocities 
 float SpawnRadius = 10.0f;
 float HalfPlaneOrientation = -5.0f;
 bool isDragging = false;
 float launchPower = 5.0f;
 float maxPullDistance = 120.0f;

 BirdType currentBirdType = CIRCLE_BIRD;
 PhyscicsBody* BirdOnSlingShot = nullptr;

int main()
{
    
    sim.bounds = Bounds2D(screenHeight + margin, (float)0 - margin,  0 - margin, screenWidth + margin);

    InitWindow(screenWidth, screenHeight," lab 1- game2005");
    SetTargetFPS(TARGET_FPS);
    //birdPosition = { 30, (float)(screenHeight - 50) };
    launchPosition = launchPosition;
    BirdOnSlingShot = CreateBird(currentBirdType, launchPosition);
    //launchPosition = { 30, (float)(screenHeight - 50) };
    //
    //Circle* target = new Circle();//new keyword allocates memory for an object and returns pointers to it
    //target->radius = 50;
    //target->position = { 900, (float)screenHeight - 200};
    //target->gravityScale = 0.0f;
    //sim.Add((PhyscicsBody*) target);//& is a referance operator. &variable gets the address of the variable to make a pointer
    // using "new" keyword also requires you to delete the object the pointer points to with "delete" or it will never be deallocated 
    //allocated memory that is never deallocated is called a "memory leak" which causes your program to use more RAM for no reason
    
   /* HalfPlane* ground = new HalfPlane();
    ground->position = { 800, (float)screenHeight - 20 };
    ground->setOrientation(HalfPlaneOrientation);
    ground->gravityScale = 0.0f;
    sim.Add(ground);

    AABB* block = new AABB();
    block->position = { 500, (float)screenHeight - 300 };
    block->gravityScale = 0.0f;
    sim.Add(block);*/
    AABB* bottomBlock = new AABB();
    bottomBlock->position = { 600, (float)screenHeight - 30};
    bottomBlock->isStatic = true;
    bottomBlock->gravityScale = 0.0f;
    bottomBlock->width = 1200;
    bottomBlock->height = 50;
    bottomBlock->color = BLACK;
    sim.Add(bottomBlock);


   //---------------pillars boxes-------------- 
    AABB* top = new AABB();
    top->position = {700, 700};
    top->mass = 10.0f;
    sim.Add(top);

    AABB* middle = new AABB();
    middle->position = { 700, 600 };
    middle->mass = 10.0f;
    sim.Add(middle);

    AABB* bottom = new AABB();
    bottom->position = { 700, 500 };
    bottom->mass = 10.0f;
    sim.Add(bottom);

    AABB* righttop = new AABB();
    righttop->position = {1000, 700};
    righttop->mass = 10.0f;
    sim.Add(righttop);

    AABB* rightmiddle = new AABB();
    rightmiddle->position = { 1000, 600 };
    rightmiddle->mass = 10.0f;
    sim.Add(rightmiddle);

    AABB* rightbottom = new AABB();
    rightbottom->position = { 1000, 500 };
    rightbottom->mass = 10.0f;
    sim.Add(rightbottom);
   //----------roof---------------------- 
    AABB* roof = new AABB();
    roof->position = { 850, 450 };
    roof->mass = 10.0f;
    roof->height = 40;
    roof->width = 400;
    sim.Add(roof);
    //-------------------pigs------------------------------
    CirclePig* pig = new CirclePig();
    pig->position = { 780, 750 };
    pig->radius = 40;
    pig->color = GREEN;
    pig->mass = 5;
    sim.Add(pig);

    CirclePig* rightpig = new CirclePig();
    rightpig->position = { 920, 750 };
    rightpig->radius = 40;
    rightpig->color = GREEN;
    rightpig->mass = 5;
    sim.Add(rightpig);

    CirclePig* toppig = new CirclePig();
    toppig->position = { 850, 400 };
    toppig->radius = 40;
    toppig->color = GREEN;
    toppig->mass = 5;
    sim.Add(toppig);


    while (!WindowShouldClose())
    {

        BeginDrawing();
        ClearBackground(LIGHTGRAY);
        DrawText("Thomas Alves ID:101422210", 10, 780, 15, BLACK);
        DrawRectangle(0, 0, 400, 200, Color{ 0, 0, 0, 50 });

        //GuiSlider(Rectangle{ 100, 5, 100, 20 }, "launchSpeed", TextFormat("%.2f", launchSpeed), &launchSpeed, 1, 1000);
        //GuiSlider(Rectangle{ 100, 30, 100, 20 }, "launchAngle", TextFormat("%.2f", launchAngle), &launchAngle, -90, 0);
        //GuiSlider(Rectangle{ 100, 60, 100, 20 }, "gravity", TextFormat("%.2f", sim.gravity.y), &sim.gravity.y, 0, 200);
        //GuiSlider(Rectangle{ 100, 90, 100, 20 }, "drag", TextFormat("%.2f", spawnDrag), &spawnDrag, 0, 1);
        //GuiSlider(Rectangle{ 100, 120, 100, 20 }, "Radius", TextFormat("%.2f", SpawnRadius), &SpawnRadius, 2, 50);
        ////GuiSlider(Rectangle{ 100, 150, 100, 20 }, "Ground", TextFormat("%.2f", ground->position.y), &ground->position.y, 0, screenHeight);
        //GuiSlider(Rectangle{ 100, 180, 100, 20 }, "Ground Angle", TextFormat("%.2f", HalfPlaneOrientation), &HalfPlaneOrientation, -180,180);
        
        //ground->setOrientation(HalfPlaneOrientation);

        /*if (IsKeyDown(KEY_UP)) {
            launchPosition.y -= LaunchAngleAdjustmentSpeed * GetFrameTime();

        } if (IsKeyDown(KEY_DOWN)) {
            launchPosition.y += LaunchAngleAdjustmentSpeed * GetFrameTime();
        }*/

        //Vector2 velocityPreview = { cosf(launchAngle * DEG2RAD) * launchSpeed, sinf(launchAngle * DEG2RAD) * launchSpeed }; // use speed and angle 
        //DrawCircleV(launchPosition, 10, RED);
        //DrawLineEx(launchPosition, launchPosition + velocityPreview, 2, RED);
        Vector2 mousePosition = GetMousePosition();

        if (IsKeyPressed(KEY_ONE))// for cycling thoug hey1 or key 2 for block bird or cicle bird
        {
            currentBirdType = CIRCLE_BIRD;


            if (BirdOnSlingShot != nullptr) // if the birdonslingshot variable is nothing or has a memory address 
            {
                delete BirdOnSlingShot;//if its not a nullptr then delete
            }

            BirdOnSlingShot = CreateBird(currentBirdType, launchPosition);
            isDragging = false;
        }

        if (IsKeyPressed(KEY_TWO))//^ same as up
        {
            currentBirdType = BLOCK_BIRD;

            if (BirdOnSlingShot != nullptr)//same things as the one up top
            {
                delete BirdOnSlingShot;
            }

            BirdOnSlingShot = CreateBird(currentBirdType, launchPosition);
            isDragging = false;
        }

        if (BirdOnSlingShot != nullptr)
        {
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !isDragging) // if the player is pressing the bhird with the correct mouse botton and its is currently not draggin
            {
                if (IsMouseOverBird(BirdOnSlingShot, mousePosition))// checks if mouse is over bird 
                {
                    isDragging = true; // draggin is true 
                }
            }

            if (isDragging && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) // if its dragging is true and its using the correct mouse button
            {
                Vector2 pullDirection = mousePosition - launchPosition;// gets the pull direction 
                float pullDistance = Vector2Length(pullDirection); // gets the pull distance
                
                if (pullDistance > maxPullDistance)// if pull distance is greater than max pull
                {
                    pullDirection = Vector2Normalize(pullDirection) * maxPullDistance;// 
                }

                BirdOnSlingShot->position = launchPosition + pullDirection; // sets the position of the bird ont eh sligshot with the pull direction
            }

            
            if (isDragging && IsMouseButtonReleased(MOUSE_BUTTON_LEFT))// if it is dragging and player let go of mouse button
            {
                Vector2 launchDirection = launchPosition - BirdOnSlingShot->position;// launch direction determined by postions minus the posidiotn on the slingshot 
                float pullDistance = Vector2Length(launchDirection); // pull distatnce is the vector legth of launch direction

                if (pullDistance > 0)// if pull distance is greater then 0 ( it is actually pulling as to not account for it not being pulled but still geting launched 
                {
                    launchDirection = Vector2Normalize(launchDirection);// gets the launch direction
                    float launchImpulse = pullDistance * launchPower * BirdOnSlingShot->mass;// sets the imulse with distance , launchpower, mass
                    BirdOnSlingShot->ApplyImpluse(launchDirection * launchImpulse); // aplying impulse to the bird on the sling shot
                    sim.Add(BirdOnSlingShot); // adding to sim 
                    BirdOnSlingShot = nullptr; // makmng bird a nullptr becasue it currently has nothing in the varible location
                }

                isDragging = false; // dragging is false 
            }
        }

        
        DrawCircleV(launchPosition, 5, DARKBROWN); // draw sling shot middle dot 

        
        if (BirdOnSlingShot != nullptr)// draws both sling shot strings 
        {
            DrawLineEx(Vector2{ launchPosition.x - 10, launchPosition.y }, BirdOnSlingShot->position, 5, BROWN);
            DrawLineEx(Vector2{ launchPosition.x + 10, launchPosition.y }, BirdOnSlingShot->position, 5, BROWN);
            BirdOnSlingShot->Draw();//drawing the bird on the sling shot
        }
        // text for assignment bio
        DrawText("Assignment 2 Game2005", 400, 10, 40, WHITE);
        DrawText("Thomas Alves (101422210)", 400, 45, 30, BLACK);
        DrawText("press 1 for: Circle Bird", 20, 20, 20, RED);
        DrawText("press 2 for: box Bird", 20, 40, 20, BLUE);
        DrawText("drag the bird to shoot", 20, 60, 20, BLACK);

        if (currentBirdType == CIRCLE_BIRD) // if the current bird is the circle bird 
        {
            DrawText("Current bird is a : cirlce bird", 20, 120, 20, RED);// apply the text bio for the circle bird 
            DrawText("its' Mass: 1.0", 20, 140, 20, BLACK);
        }
        else// if the bird is teh block bird
        {
            DrawText("Current Bird is a: block bird", 20, 120, 20, BLUE);//  apply text for the bio of the block bird
            DrawText("it's Mass: 3.0", 20, 140, 20, BLACK);
        }
        ////lab2 stuff
        //if (IsKeyPressed(KEY_SPACE)) 
        //{
        //    Circle* birdToLaunch = new Circle();
        //    birdToLaunch->color = YELLOW;
        //    birdToLaunch->radius = SpawnRadius;
        //    birdToLaunch->position = launchPosition;
        //    birdToLaunch->velocity = velocityPreview;
        //    birdToLaunch->drag = spawnDrag;
        //    sim.Add(birdToLaunch);

        //    /*AABB* blocktolaunch = new AABB();
        //    blocktolaunch->color = BLUE;
        //    blocktolaunch->position = launchPosition;
        //    blocktolaunch->drag = spawnDrag;
        //    blocktolaunch->velocity = velocityPreview;
        //    blocktolaunch->mass = 10;
        //    sim.Add(blocktolaunch);*/
        //}

        sim.Update();
        sim.Draw();
        
        sim.ClearOutOfBounds();
            

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
