# CS 330 Computer Graphics and Visualization

This repository holds my final project and other work for CS 330 at Southern New Hampshire University.

## Contents

| File or folder | What it is |
|---|---|
| `7-1_FinalProject/` and `7-1_FinalProject.zip` | **3D Scene:** a C++ and OpenGL scene based on a photo of my reading corner. It has a mug on a coaster with steam, a stack of books and a table mat on a wooden table. |
| `Design Decisions.docx` | **Design Decisions document:** a two-page paper that explains the development choices, the camera controls and the custom functions in the 3D scene. |
| `8-2_Assignment/` and `8-2_Assignment.zip` | **Module Eight collision game:** a 2D falling-rocks game. Balls bounce off walls, metal bumpers and a mouse-controlled racket, crack and break textured rocks, and merge or swap colors when they hit each other. It includes sound effects. |
| `8-2-Assignment.docx` | A short write-up that explains the collision rules in the Module Eight game. |
| `OpenGL_Game_2D/` and `OpenGL_Game_2D.zip` | **Breakout:** my build of the 2D Breakout game from the LearnOpenGL "In Practice: 2D Game" chapters (de Vries, n.d.), with levels, power-ups, particles, post-processing effects, text and audio. I added a CMake setup and a `build.sh` script that packages the game for macOS and Windows. |
| `movie.mp4` | A screen recording of about three minutes that shows the projects being built in Visual Studio and then running. |

## References

de Vries, J. (n.d.). *Breakout*. LearnOpenGL. https://learnopengl.com/In-Practice/2D-Game/Breakout (licensed under CC BY 4.0)

## Reflection

### How do I approach designing software?

Before this course, I usually started a program by writing code and fixing the design later. In Milestone One, I had to do the opposite. I took a photo of my desk and broke each object into basic shapes before I wrote any code. The mug became a cylinder with a torus for the handle, and each book became a box with a flattened cylinder for the spine. This step looked simple, but it saved me time later because I already knew which meshes and textures each object needed.

The project also helped me think about reuse at the design stage. My first version drew the mug and the book with long blocks of code that only worked in one place. When I wanted a second book, I had to copy everything. I redesigned these parts as RenderMug() and RenderBook() functions that take a parent transform, so one call places a whole object anywhere in the scene. I plan to use the same process in future work: break the problem into small parts first, then design each part so it can be used more than once.

### How do I approach developing programs?

I developed the scene in small steps and tested after each change. Shapes came first, then textures, then lighting, and the camera came last. Working this way made bugs easier to find, because I knew the problem was in the last thing I changed. When the program crashed after I loaded larger textures, I could trace the crash to the new image files. The rows were not 4-byte aligned, and setting GL_UNPACK_ALIGNMENT to 1 fixed it.

Iteration was a large part of the work. The lighting went through several versions. My first attempt used only point lights, and the scene looked flat. I then added directional, point and spot lights with different colors, tried a sunset look, and finally settled on a warm key light with a cool fill light because it looked closer to the real room. The book spine also took many small changes before its shape matched the photo. A bug with blended textures taught me to check the basics first. The blend did not appear for a long time, and the reason was a stale copy of the shader file and a function I never called.

My approach changed across the milestones. In the early milestones I tried to write a whole feature at once. By the end, I made one small change, ran the program and looked at the result before moving on. I also added small tools to help me test, such as showing the camera speed in the window title.

### How can computer science help me in reaching my goals?

For my education, this course gave the math in my linear algebra class a real use. Matrices and vectors stopped being only numbers on paper when I used them to move the camera, rotate objects and place lights. I expect this to help in later courses that need math, and in my capstone, where I want to build a larger C++ project.

For my career, I am aiming for backend and systems software engineering first, and later application security. Most of the work in this course was not about art. It was about managing GPU resources in C++, reading error output carefully and debugging problems that did not show an obvious message. These skills apply to backend code as well. Graphics also showed me how much a clear visual can help a user understand data, which can be useful for building dashboards or tools that present security findings.
