# Glitchbending pipeline via heart rate sensor

Using a heartrate sensor to control the output of a glitch-bending pipeline.

What is glitchbending/hex-editing?

Jpeg images and other file formats are made up in binary (01's)
You are able to arrange the binary code in the file format to create unique glitchs/distortion

key things to note:

- the first + last 100~ lines in the binary file is the most important part, because it makes up the file format. do not delete or rearrange because it will def break the file
- you can go into glitch bending doesnt always need to have a proper system
- but it is possible to create a consistent system based on where you are delete/rearranging the bytes in the file
- you can create thresholds to try to restrict the areas of glitch bending but still unique in every image due to your randomness threshold

## Baseline goal:

Create a program the user will take a selfie -> the heart rate sensor is connected to it. It will disingrate based on the live output of the heart rate sensor. Actual bytes will be destroyed or rearranged in the jpeg image.

## Target Goal:

Crete a program where the user uploads an OBJ file(a 3D scan of their body). It will disingrate base on live output of the heart rate sensor. With actual destructive changes in the OBJ file itself(deleting/bending) vertices, planes, and edges.

## Key Problems:

- Lack of documentation of this process
- Previously has been done via existing hex-editor
- No GUI or visual output of this distruction, kind of had to vibe based
- The OBJ file byte makeup is much more unique and difficult to work with compared to a jpeg.

## Previous work/research:

- Created the glitch jpeg pipeline using python
- Have connected heart rate sensor to p5js

## Next steps:

- Connect live sensor input to the pipeline
- Probably fine-tuning the ratio of BPM or heart rate spikes -> byte removal/rearrange

## Next Next steps:

- Research more into OBJ file type
- Figure out the glitch blending on an OBJ file
- Connect the heart rate sensor to the obj glitch bending pipeline

Important links/info:

https://pixelnoizz.wordpress.com/tag/3d-glitch/

https://www.reddit.com/r/Cinema4D/comments/4723uw/i_decided_to_databend_one_of_my_old_c4d_projects/?solution=18de62e9e3fcaec118de62e9e3fcaec1&js_challenge=1&jsc_token=2824be10929bdc604753c70a67a1c331e90f80af98e4b93105ab829dd0b3a4ea&jsc_orig_r=

- https://www.srcxor.org/blog/3d-glitching/

Info about how OBJ files format works:

_each file is made up of_

- v = vertices (List of geometric vertices, with (x, y, z, [w]) coordinates, w is optional and defaults to 1.0.)
  - 3 dimensional coordinates of the 8 vertices of thast make up each plane
- vn = vertex normal (# List of vertex normals in (x,y,z) form; normals might not be unit vectors.)
  - just means the directions it can go on a x/y/x coordinate system (direction of where the vertex is pointing to in the x/y/z system)
- vt = vertex textures (# List of texture coordinates, in (u, [v, w]) coordinates, these will vary between 0 and 1. v, w are optional and default to 0.)
  - these are points on a the x/y coordinate system to make up your texture

- f = faces
  - specification for all faces
  - there are usually 3 entries, each having 3

f 1/1/1 2/2/1 3/3/1
first entry = stands for the first vertices entry coordinate
second entry = stands for first the vertex texture
last entry = stands for the vertex normal

f [1(row 1 of V)/1(row 1 of VT)/1(row 1 of VN)] = V / VT / VN

each row is 1 triangle
first letter of each entry -> formation of Vertices (edge)
second letter of each entry -> formation of the vertices texture (plane)
last letter of each entry -> formation of the vertices normal (points->vertices)

this process continues based on the given list in each (v,vt,vn) category to form a 3 dimensional form

in opengl, 3 dimensional objections are composed of triangles

creating a python pipline

- have python open obj file as text
- find (f {#}/{#}/{#}....)
- insert randomizer to delete an f row

people to contact:

- glitch arts collective
- lark vcr

vector module:

euclidean vector
if we are trying to plot things in 2D, we use x/y || -x/-y coordinate system




# andy quitmeyer

- backpacks that are makerspaces
- insects as a sensor?
- biodiversity as a sensor
- mothbox 
- playing your dataset
- a dataset can be art or style
- seedsstudio (bio hardware)
- dinalab

questions:
- im curious about seeds studio, im interested in electronics but concerned abt the sustainability aspect

projects to look into:

Lilypatch: Soft Breakout Board for Digital Hiking

# ian ingram

-  lora based sensors
-  summmer fellowship programs (12 week program)
- 


projects to look into:

# sara baery
- 

projects to look into:

# kyle mcdonald 
- interested in a place to start looking
- cut it into small chucnks (song becomes a path)
- whales have recursive sons :0
- asking questions instead of getting answers
- neural network, everything can be remarkable 
- what can be captured
- who decides what is evidence of a capture
- does a capture 



projects to look into:



things to bring up:
- to andy, 
- do you ever think about making computing or electronics hardware more
- do you ever consider the aspect of creating more sustainable ways to intergrate into hardware


- are you guys thinking about creating more sustaibale ways to intergrate into hardware/electronics
- especially when you guys are working in the wild
- idk if you have seen mushrooms potentially becoming a memory chip due to their 

- are you thinking about bio-computing or creating more sustainable alternatives to implement in hardware/electronics
- like how people have been researching how fungi can potentially become an alternative to storing data `



- https://medium.com/write-a-catalyst/the-breakthrough-mushrooms-as-organic-memory-chips-f8f32fa5e9a1

- https://levelup.gitconnected.com/beyond-silicon-unlocking-bio-ais-future-with-fungal-logic-gates-ce70fc537fca


