#include <GL/glew.h>
#include <GL/freeglut.h>
#include <SOIL/SOIL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

constexpr float pi = 3.14f;
constexpr int initial_window_width = 800;
constexpr int initial_window_height = 450;
constexpr int window_position_x = 100;
constexpr int window_position_y = 100;
constexpr float initial_camera_x = 35.0f;
constexpr float initial_camera_y = 3.0f;
constexpr float initial_camera_z = 1.0f;
constexpr float initial_look_x = 0.0f;
constexpr float initial_look_y = 0.0f;
constexpr float initial_look_z = 0.0f;
constexpr float initial_yaw = 180.0f;
constexpr float initial_pitch = 0.0f;
constexpr float default_movement_speed = 1.0f;
constexpr float mouse_sensitivity = 0.1f;
constexpr float max_pitch = 89.0f;
constexpr float min_pitch = -89.0f;
constexpr float skybox_size = 50.0f;
constexpr float world_boundary = 50.0f;
constexpr float ground_y_level = -1.0f;
constexpr float ground_y_offset = -0.99f;
constexpr float road_width = 5.0f;
constexpr float road_inner_boundary = 15.0f;
constexpr float road_outer_boundary = 20.0f;
constexpr float car_y_level = -0.4f;
constexpr float car_acceleration = 0.1f;
constexpr float car_deceleration = 0.2f;
constexpr float max_car_speed = 10.0f;
constexpr float min_car_speed = -10.0f;
constexpr float car_rotation_speed = 2.0f;
constexpr float car_width = 2.0f;
constexpr float car_height = 1.0f;
constexpr float car_depth = 4.0f;
constexpr float npc_car_speed = 0.01f;
constexpr float waypoint_arrival_threshold = 0.1f;
constexpr int num_skybox_textures = 6;
constexpr int num_car_textures = 6;
constexpr float building_height = 10.0f;
constexpr float building_width = 5.0f;
constexpr float building_depth = 5.0f;
constexpr float tree_height = 4.0f;
constexpr float tree_width = 2.0f;
constexpr float tree_depth = 2.0f;
constexpr float streetlight_height = 10.0f;
constexpr float streetlight_width = 0.2f;
constexpr float streetlight_depth = 0.2f;
constexpr float ground_offset = -1.0f;
constexpr float sun_radius = 2.0f;
constexpr int sun_slices = 30;
constexpr int sun_stacks = 30;
constexpr float sun_movement_speed = 1.0f;
constexpr float streetlight_bulb_radius = 0.5f;

struct object
{
	float x, y, z;
	float width, height, depth;
	float rotation = 0.0f;
	float speed = 0.0f;
	GLuint texture;
	int waypoint_index = 0;
	bool is_player = false;
	bool is_streetlight = false;
};

namespace
{
	int width = initial_window_width;
	int height = initial_window_height;
	float camera_x = initial_camera_x;
	float camera_y = initial_camera_y;
	float camera_z = initial_camera_z;
	float look_x = initial_look_x;
	float look_y = initial_look_y;
	float look_z = initial_look_z;
	float yaw = initial_yaw;
	float pitch = initial_pitch;
	bool is_fullscreen = false;
	float movement_speed = default_movement_speed;
	float sun_x = -50.0f;
	float sun_y = 25.0f;
	float sun_z = 0.0f;
	GLuint skybox_textures[num_skybox_textures];
	GLuint asphalt_texture;
	GLuint building_texture;
	GLuint tree_texture;
	GLuint car_textures[num_car_textures];
	std::vector<object> static_objects;
	std::vector<object> cars;
	std::vector<std::pair<float, float>> waypoints = { {-17.5f, -17.5f}, {17.5f, -17.5f}, {17.5f, 17.5f}, {-17.5f, 17.5f}, {-17.5f, -17.5f} };

	GLuint load_texture(const char* filename)
	{
		const GLuint id = SOIL_load_OGL_texture(filename, SOIL_LOAD_AUTO, SOIL_CREATE_NEW_ID, SOIL_FLAG_MIPMAPS | SOIL_FLAG_INVERT_Y | SOIL_FLAG_NTSC_SAFE_RGB | SOIL_FLAG_COMPRESS_TO_DXT);
		if (!id)
		{
			printf("SOIL loading error: '%s', filename: %s\n", SOIL_last_result(), filename);
		}
		return id;
	}

	void set_texture_parameters(const GLint wrap_s, const GLint wrap_t)
	{
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap_s);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap_t);
	}

	void add_static_object(const float x, const float z, const float w, const float h, const float d, const GLuint t, const bool is_streetlight = false)
	{
		static_objects.push_back({ x, ground_offset + h / 2.0f, z, w, h, d, 0, 0, t, 0, false, is_streetlight });
	}

	void update_look_at()
	{
		look_x = camera_x + static_cast<float>(cos(yaw * pi / 180.0)) * static_cast<float>(cos(pitch * pi / 180.0));
		look_y = camera_y + static_cast<float>(sin(pitch * pi / 180.0));
		look_z = camera_z + static_cast<float>(sin(yaw * pi / 180.0) * cos(pitch * pi / 180.0));
	}

	void toggle_fullscreen()
	{
		is_fullscreen = !is_fullscreen;
		if (is_fullscreen)
		{
			glutFullScreen();
		}
		else
		{
			glutReshapeWindow(initial_window_width, initial_window_height);
			glutPositionWindow(window_position_x, window_position_y);
		}
	}

	void init_sun_light()
	{
		glEnable(GL_LIGHTING);
		glEnable(GL_LIGHT0);
		constexpr GLfloat light_ambient[] = { 0.4f, 0.4f, 0.4f, 1.0f };
		constexpr GLfloat light_diffuse[] = { 1.0f, 1.0f, 0.9f, 1.0f };
		constexpr GLfloat light_specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
		glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
		glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
		glLightfv(GL_LIGHT0, GL_SPECULAR, light_specular);
		glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 1.0f);
		glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.002f);
		glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.0001f);
		glEnable(GL_COLOR_MATERIAL);
		glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
	}

	void init_streetlight_lights()
	{
		int light_index = 1;
		for (const auto& obj : static_objects)
		{
			if (obj.is_streetlight)
			{
				glEnable(GL_LIGHT0 + light_index);
				constexpr GLfloat light_ambient[] = { 0.2f, 0.2f, 0.1f, 1.0f };
				constexpr GLfloat light_diffuse[] = { 1.0f, 0.9f, 0.7f, 1.0f };
				constexpr GLfloat light_specular[] = { 0.7f, 0.7f, 0.5f, 1.0f };
				const GLfloat light_position[] = { obj.x, obj.y + obj.height, obj.z, 1.0f };
				glLightfv(GL_LIGHT0 + light_index, GL_AMBIENT, light_ambient);
				glLightfv(GL_LIGHT0 + light_index, GL_DIFFUSE, light_diffuse);
				glLightfv(GL_LIGHT0 + light_index, GL_SPECULAR, light_specular);
				glLightfv(GL_LIGHT0 + light_index, GL_POSITION, light_position);
				glLightf(GL_LIGHT0 + light_index, GL_CONSTANT_ATTENUATION, 0.8f);
				glLightf(GL_LIGHT0 + light_index, GL_LINEAR_ATTENUATION, 0.15f);
				glLightf(GL_LIGHT0 + light_index, GL_QUADRATIC_ATTENUATION, 0.05f);
				constexpr GLfloat spot_direction[] = { 0.0f, -1.0f, 0.0f };
				glLightfv(GL_LIGHT0 + light_index, GL_SPOT_DIRECTION, spot_direction);
				glLightf(GL_LIGHT0 + light_index, GL_SPOT_CUTOFF, 60.0f);
				glLightf(GL_LIGHT0 + light_index, GL_SPOT_EXPONENT, 10.0f);
				light_index++;
				if (light_index >= 8) break;
			}
		}
	}

	void init_scene()
	{
		const char* skybox_files[] = { "negx.jpg", "negy.jpg", "negz.jpg", "posx.jpg", "posy.jpg", "posz.jpg" };
		for (int i = 0; i < num_skybox_textures; i++)
		{
			skybox_textures[i] = load_texture(skybox_files[i]);
		}
		asphalt_texture = load_texture("asphalt.jpg");
		building_texture = load_texture("building.png");
		tree_texture = load_texture("tree.png");
		const char* car_files[] = { "car_back.png", "car_front.png", "car_left.png", "car_right.png", "car_top.png", "car_bottom.png" };
		for (int i = 0; i < num_car_textures; i++)
		{
			car_textures[i] = load_texture(car_files[i]);
		}
		struct object_placement
		{
			float x, z;
		};
		object_placement building_positions[] = { {-25.0f, -25.0f}, {25.0f, -25.0f}, {-25.0f, 25.0f}, {25.0f, 25.0f}, {0.0f, -25.0f}, {0.0f, 25.0f} };
		object_placement tree_positions[] = { {-10.0f, -10.0f}, {10.0f, 10.0f}, {10.0f, -10.0f}, {-10.0f, 10.0f} };
		object_placement streetlight_positions[] = { {-14.0f, -14.0f}, {14.0f, -14.0f}, {-14.0f, 14.0f}, {14.0f, 14.0f} };
		for (const auto& [x, z] : building_positions)
		{
			add_static_object(x, z, building_width, building_height, building_depth, building_texture);
		}
		for (const auto& [x, z] : tree_positions)
		{
			add_static_object(x, z, tree_width, tree_height, tree_depth, tree_texture);
		}
		for (const auto& [x, z] : streetlight_positions)
		{
			add_static_object(x, z, streetlight_width, streetlight_height, streetlight_depth, 0, true);
		}
		cars.push_back({ 0.0f, car_y_level, 0.0f, car_width, car_height, car_depth, 0.0f, 0.0f, car_textures[0], 0, true });
		cars.push_back({ -20.0f, car_y_level, -17.5f, car_width, car_height, car_depth, 0.0f, npc_car_speed, car_textures[0] });
		cars.push_back({ -30.0f, car_y_level, -17.5f, car_width, car_height, car_depth, 0.0f, npc_car_speed, car_textures[0] });
		init_sun_light();
		init_streetlight_lights();
	}

	void draw_quad(const float x1, const float y1, const float z1, const float x2, const float y2, const float z2, const float x3, const float y3, const float z3, const float x4, const float y4, const float z4, const float u1 = 0.0f, const float v1 = 0.0f, const float u2 = 1.0f, const float v2 = 1.0f)
	{
		const float ux = x2 - x1;
		const float uy = y2 - y1;
		const float uz = z2 - z1;
		const float vx = x4 - x1;
		const float vy = y4 - y1;
		const float vz = z4 - z1;
		float nx = (uy * vz) - (uz * vy);
		float ny = (uz * vx) - (ux * vz);
		float nz = (ux * vy) - (uy * vx);
		if (const float length = sqrtf(nx * nx + ny * ny + nz * nz); length > 0)
		{
			nx /= length;
			ny /= length;
			nz /= length;
		}
		glBegin(GL_QUADS);
		glNormal3f(nx, ny, nz);
		glTexCoord2f(u1, v1);
		glVertex3f(x1, y1, z1);
		glTexCoord2f(u2, v1);
		glVertex3f(x2, y2, z2);
		glTexCoord2f(u2, v2);
		glVertex3f(x3, y3, z3);
		glTexCoord2f(u1, v2);
		glVertex3f(x4, y4, z4);
		glEnd();
	}

	void draw_skybox()
	{
		glEnable(GL_TEXTURE_2D);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		const float vertices[6][4][3] = {
			{
				{-skybox_size, -skybox_size, skybox_size}, {-skybox_size, -skybox_size, -skybox_size},
				{-skybox_size, skybox_size, -skybox_size}, {-skybox_size, skybox_size, skybox_size}
			},
			{
				{-skybox_size, -skybox_size, skybox_size}, {skybox_size, -skybox_size, skybox_size},
				{skybox_size, -skybox_size, -skybox_size}, {-skybox_size, -skybox_size, -skybox_size}
			},
			{
				{-skybox_size, -skybox_size, -skybox_size}, {skybox_size, -skybox_size, -skybox_size},
				{skybox_size, skybox_size, -skybox_size}, {-skybox_size, skybox_size, -skybox_size}
			},
			{
				{skybox_size, -skybox_size, -skybox_size}, {skybox_size, -skybox_size, skybox_size},
				{skybox_size, skybox_size, skybox_size}, {skybox_size, skybox_size, -skybox_size}
			},
			{
				{-skybox_size, skybox_size, -skybox_size}, {skybox_size, skybox_size, -skybox_size},
				{skybox_size, skybox_size, skybox_size}, {-skybox_size, skybox_size, skybox_size}
			},
			{
				{skybox_size, -skybox_size, skybox_size}, {-skybox_size, -skybox_size, skybox_size},
				{-skybox_size, skybox_size, skybox_size}, {skybox_size, skybox_size, skybox_size}
			}
		};
		for (int i = 0; i < 6; i++)
		{
			constexpr float tex_max = 1.0f;
			constexpr float tex_min = 0.0f;
			glBindTexture(GL_TEXTURE_2D, skybox_textures[i]);
			draw_quad(
				vertices[i][0][0], vertices[i][0][1], vertices[i][0][2],
				vertices[i][1][0], vertices[i][1][1], vertices[i][1][2],
				vertices[i][2][0], vertices[i][2][1], vertices[i][2][2],
				vertices[i][3][0], vertices[i][3][1], vertices[i][3][2],
				tex_max, tex_min, tex_min, tex_max
			);
		}
		glDisable(GL_TEXTURE_2D);
	}

	void draw_ground()
	{
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, skybox_textures[1]);
		set_texture_parameters(GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE);
		glNormal3f(0.0f, 1.0f, 0.0f);
		draw_quad(
			-world_boundary, ground_y_level, -world_boundary,
			world_boundary, ground_y_level, -world_boundary,
			world_boundary, ground_y_level, world_boundary,
			-world_boundary, ground_y_level, world_boundary
		);
		glDisable(GL_TEXTURE_2D);
	}

	void draw_roads()
	{
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, asphalt_texture);
		set_texture_parameters(GL_REPEAT, GL_REPEAT);
		constexpr float road_segments[][4] = {
			{-road_outer_boundary, -road_outer_boundary, road_outer_boundary, -road_inner_boundary},
			{road_inner_boundary, -road_outer_boundary, road_outer_boundary, road_outer_boundary},
			{-road_outer_boundary, road_inner_boundary, road_outer_boundary, road_outer_boundary},
			{-road_outer_boundary, -road_outer_boundary, -road_inner_boundary, road_outer_boundary}
		};
		for (const auto road_segment : road_segments)
		{
			draw_quad(
				road_segment[0], ground_y_offset, road_segment[1],
				road_segment[2], ground_y_offset, road_segment[1],
				road_segment[2], ground_y_offset, road_segment[3],
				road_segment[0], ground_y_offset, road_segment[3],
				0, 0, road_width, road_width
			);
		}
		glDisable(GL_TEXTURE_2D);
	}

	void draw_sun()
	{
		glPushMatrix();
		glTranslatef(sun_x, sun_y, sun_z);
		glDisable(GL_LIGHTING);
		glColor3f(1.0f, 1.0f, 1.0f);
		GLUquadric* quadric = gluNewQuadric();
		gluSphere(quadric, sun_radius, sun_slices, sun_stacks);
		gluDeleteQuadric(quadric);
		glEnable(GL_LIGHTING);
		glColor3f(1.0f, 1.0f, 1.0f);
		glPopMatrix();
	}

	void draw_streetlight_bulbs()
	{
		for (const auto& obj : static_objects)
		{
			if (obj.is_streetlight)
			{
				glPushMatrix();
				glTranslatef(obj.x, obj.y + obj.height / 2, obj.z);
				glDisable(GL_LIGHTING);
				glColor3f(1.0f, 1.0f, 0.5f);
				GLUquadric* quadric = gluNewQuadric();
				gluSphere(quadric, streetlight_bulb_radius, 10, 10);
				gluDeleteQuadric(quadric);
				glEnable(GL_LIGHTING);
				glColor3f(1.0f, 1.0f, 1.0f);
				glPopMatrix();
			}
		}
	}

	void draw_car(const object& car)
	{
		glEnable(GL_TEXTURE_2D);
		const float w = car.width / 2;
		const float h = car.height / 2;
		const float d = car.depth / 2;
		glPushMatrix();
		glTranslatef(car.x, car.y, car.z);
		glRotatef(car.rotation, 0, 1, 0);
		constexpr GLfloat mat_ambient[] = { 0.7f, 0.7f, 0.7f, 1.0f };
		constexpr GLfloat mat_diffuse[] = { 0.8f, 0.8f, 0.8f, 1.0f };
		constexpr GLfloat mat_specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
		constexpr GLfloat mat_shininess[] = { 50.0f };
		glMaterialfv(GL_FRONT, GL_AMBIENT, mat_ambient);
		glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_diffuse);
		glMaterialfv(GL_FRONT, GL_SPECULAR, mat_specular);
		glMaterialfv(GL_FRONT, GL_SHININESS, mat_shininess);
		const float vertices[][4][3] = {
			{{-w, -h, -d}, {w, -h, -d}, {w, h, -d}, {-w, h, -d}},
			{{w, -h, d}, {-w, -h, d}, {-w, h, d}, {w, h, d}},
			{{-w, -h, d}, {-w, -h, -d}, {-w, h, -d}, {-w, h, d}},
			{{w, -h, -d}, {w, -h, d}, {w, h, d}, {w, h, -d}},
			{{-w, h, -d}, {w, h, -d}, {w, h, d}, {-w, h, d}},
			{{-w, -h, d}, {w, -h, d}, {w, -h, -d}, {-w, -h, -d}}
		};
		for (int i = 0; i < 6; i++)
		{
			glBindTexture(GL_TEXTURE_2D, car_textures[i]);
			draw_quad(
				vertices[i][0][0], vertices[i][0][1], vertices[i][0][2],
				vertices[i][1][0], vertices[i][1][1], vertices[i][1][2],
				vertices[i][2][0], vertices[i][2][1], vertices[i][2][2],
				vertices[i][3][0], vertices[i][3][1], vertices[i][3][2]
			);
		}
		glPopMatrix();
		glDisable(GL_TEXTURE_2D);
	}

	void draw_object(const object& obj)
	{
		if (obj.is_streetlight)
		{
			glDisable(GL_TEXTURE_2D);
			glColor3f(0.3f, 0.3f, 0.3f);
			constexpr GLfloat mat_ambient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
			constexpr GLfloat mat_diffuse[] = { 0.7f, 0.7f, 0.7f, 1.0f };
			constexpr GLfloat mat_specular[] = { 0.8f, 0.8f, 0.8f, 1.0f };
			constexpr GLfloat mat_shininess[] = { 70.0f };
			glMaterialfv(GL_FRONT, GL_AMBIENT, mat_ambient);
			glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_diffuse);
			glMaterialfv(GL_FRONT, GL_SPECULAR, mat_specular);
			glMaterialfv(GL_FRONT, GL_SHININESS, mat_shininess);
			const float w = obj.width / 2;
			const float h = obj.height / 2;
			const float d = obj.depth / 2;
			const float vertices[][4][3] = {
				{
					{obj.x - w, obj.y - h, obj.z - d}, {obj.x + w, obj.y - h, obj.z - d},
					{obj.x + w, obj.y + h, obj.z - d}, {obj.x - w, obj.y + h, obj.z - d}
				},
				{
					{obj.x + w, obj.y - h, obj.z + d}, {obj.x - w, obj.y - h, obj.z + d},
					{obj.x - w, obj.y + h, obj.z + d}, {obj.x + w, obj.y + h, obj.z + d}
				},
				{
					{obj.x - w, obj.y - h, obj.z + d}, {obj.x - w, obj.y - h, obj.z - d},
					{obj.x - w, obj.y + h, obj.z - d}, {obj.x - w, obj.y + h, obj.z + d}
				},
				{
					{obj.x + w, obj.y - h, obj.z - d}, {obj.x + w, obj.y - h, obj.z + d},
					{obj.x + w, obj.y + h, obj.z + d}, {obj.x + w, obj.y + h, obj.z - d}
				},
				{
					{obj.x - w, obj.y + h, obj.z - d}, {obj.x + w, obj.y + h, obj.z - d},
					{obj.x + w, obj.y + h, obj.z + d}, {obj.x - w, obj.y + h, obj.z + d}
				},
				{
					{obj.x - w, obj.y - h, obj.z + d}, {obj.x + w, obj.y - h, obj.z + d},
					{obj.x + w, obj.y - h, obj.z - d}, {obj.x - w, obj.y - h, obj.z - d}
				}
			};
			for (const auto& vertex : vertices)
			{
				draw_quad(
					vertex[0][0], vertex[0][1], vertex[0][2],
					vertex[1][0], vertex[1][1], vertex[1][2],
					vertex[2][0], vertex[2][1], vertex[2][2],
					vertex[3][0], vertex[3][1], vertex[3][2]
				);
			}
		}
		else
		{
			glEnable(GL_TEXTURE_2D);
			glBindTexture(GL_TEXTURE_2D, obj.texture);
			set_texture_parameters(GL_REPEAT, GL_REPEAT);
			constexpr GLfloat mat_ambient[] = { 0.3f, 0.3f, 0.3f, 1.0f };
			constexpr GLfloat mat_diffuse[] = { 0.9f, 0.9f, 0.9f, 1.0f };
			constexpr GLfloat mat_specular[] = { 0.7f, 0.7f, 0.7f, 1.0f };
			constexpr GLfloat mat_shininess[] = { 60.0f };
			glMaterialfv(GL_FRONT, GL_AMBIENT, mat_ambient);
			glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_diffuse);
			glMaterialfv(GL_FRONT, GL_SPECULAR, mat_specular);
			glMaterialfv(GL_FRONT, GL_SHININESS, mat_shininess);
			const float w = obj.width / 2;
			const float h = obj.height / 2;
			const float d = obj.depth / 2;
			const float vertices[][4][3] = {
				{
					{obj.x - w, obj.y - h, obj.z - d}, {obj.x + w, obj.y - h, obj.z - d},
					{obj.x + w, obj.y + h, obj.z - d}, {obj.x - w, obj.y + h, obj.z - d}
				},
				{
					{obj.x + w, obj.y - h, obj.z + d}, {obj.x - w, obj.y - h, obj.z + d},
					{obj.x - w, obj.y + h, obj.z + d}, {obj.x + w, obj.y + h, obj.z + d}
				},
				{
					{obj.x - w, obj.y - h, obj.z + d}, {obj.x - w, obj.y - h, obj.z - d},
					{obj.x - w, obj.y + h, obj.z - d}, {obj.x - w, obj.y + h, obj.z + d}
				},
				{
					{obj.x + w, obj.y - h, obj.z - d}, {obj.x + w, obj.y - h, obj.z + d},
					{obj.x + w, obj.y + h, obj.z + d}, {obj.x + w, obj.y + h, obj.z - d}
				},
				{
					{obj.x - w, obj.y + h, obj.z - d}, {obj.x + w, obj.y + h, obj.z - d},
					{obj.x + w, obj.y + h, obj.z + d}, {obj.x - w, obj.y + h, obj.z + d}
				},
				{
					{obj.x - w, obj.y - h, obj.z + d}, {obj.x + w, obj.y - h, obj.z + d},
					{obj.x + w, obj.y - h, obj.z - d}, {obj.x - w, obj.y - h, obj.z - d}
				}
			};
			for (const auto& vertex : vertices)
			{
				draw_quad(
					vertex[0][0], vertex[0][1], vertex[0][2],
					vertex[1][0], vertex[1][1], vertex[1][2],
					vertex[2][0], vertex[2][1], vertex[2][2],
					vertex[3][0], vertex[3][1], vertex[3][2]
				);
			}
			glDisable(GL_TEXTURE_2D);
		}
	}

	void project_shadow(const object& obj, const float light_x, const float light_y, const float light_z)
	{
		const float light_pos[4] = { light_x, light_y, light_z, 1.0f };
		float shadow_matrix[16]{};
		constexpr float ground_plane[4] = { 0.0f, 1.0f, 0.0f, -ground_y_offset - 0.01f };
		const float dot = ground_plane[0] * light_pos[0] + ground_plane[1] * light_pos[1] + ground_plane[2] * light_pos[2] + ground_plane[3] * light_pos[3];
		for (int y = 0; y < 4; y++)
		{
			for (int x = 0; x < 4; x++)
			{
				shadow_matrix[y * 4 + x] = -ground_plane[y] * light_pos[x];
				if (x == y)
				{
					shadow_matrix[y * 4 + x] += dot;
				}
			}
		}
		glPushMatrix();
		glMultMatrixf(shadow_matrix);
		glTranslatef(obj.x, obj.y, obj.z);
		glRotatef(obj.rotation, 0.0f, 1.0f, 0.0f);
		glDisable(GL_LIGHTING);
		glColor4f(0.0f, 0.0f, 0.0f, 0.5f);
		const float w = obj.width / 2.0f;
		const float h = obj.height / 2.0f;
		const float d = obj.depth / 2.0f;
		const float vertices[][4][3] = {
			{{-w, -h, -d}, {w, -h, -d}, {w, h, -d}, {-w, h, -d}},
			{{w, -h, d}, {-w, -h, d}, {-w, h, d}, {w, h, d}},
			{{-w, -h, d}, {-w, -h, -d}, {-w, h, -d}, {-w, h, d}},
			{{w, -h, -d}, {w, -h, d}, {w, h, d}, {w, h, -d}},
			{{-w, h, -d}, {w, h, -d}, {w, h, d}, {-w, h, d}},
			{{-w, -h, d}, {w, -h, d}, {w, -h, -d}, {-w, -h, -d}}
		};
		for (const auto& vertex : vertices)
		{
			draw_quad(
				vertex[0][0], vertex[0][1], vertex[0][2],
				vertex[1][0], vertex[1][1], vertex[1][2],
				vertex[2][0], vertex[2][1], vertex[2][2],
				vertex[3][0], vertex[3][1], vertex[3][2]
			);
		}
		glEnable(GL_LIGHTING);
		glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
		glPopMatrix();
	}

	bool check_collision(const object& car)
	{
		for (const auto& obj : static_objects)
		{
			if (car.x + car.width / 2 > obj.x - obj.width / 2 &&
				car.x - car.width / 2 < obj.x + obj.width / 2 &&
				car.z + car.depth / 2 > obj.z - obj.depth / 2 &&
				car.z - car.depth / 2 < obj.z + obj.depth / 2)
			{
				return true;
			}
		}
		if (car.x < -world_boundary || car.x > world_boundary ||
			car.z < -world_boundary || car.z > world_boundary)
		{
			return true;
		}
		return false;
	}

	void update_car(object& car)
	{
		const float prev_x = car.x;
		const float prev_z = car.z;
		const float radians = car.rotation * static_cast<float>(pi) / 180.0f;
		if (car.is_player)
		{
			car.x += sinf(radians) * car.speed;
			car.z += cosf(radians) * car.speed;
			if (car.speed > 0.0f)
			{
				car.speed -= car_deceleration;
				car.speed = std::max(car.speed, 0.0f);
			}
			else if (car.speed < 0.0f)
			{
				car.speed += car_deceleration;
				car.speed = std::min(car.speed, 0.0f);
			}
		}
		else
		{
			if (car.waypoint_index >= static_cast<int>(waypoints.size()))
			{
				car.waypoint_index = 0;
			}
			const float target_x = waypoints[car.waypoint_index].first;
			const float target_z = waypoints[car.waypoint_index].second;
			const float delta_x = target_x - car.x;
			const float delta_z = target_z - car.z;
			if (const float distance = sqrt(delta_x * delta_x + delta_z * delta_z); distance < waypoint_arrival_threshold)
			{
				car.waypoint_index = (car.waypoint_index + 1) % static_cast<int>(waypoints.size());
			}
			else
			{
				car.rotation = static_cast<float>(atan2(delta_x, delta_z) * 180.0 / pi);
				car.x += sinf(radians) * car.speed;
				car.z += cosf(radians) * car.speed;
			}
		}
		if (check_collision(car))
		{
			car.x = prev_x;
			car.z = prev_z;
			if (car.is_player) car.speed = 0.0f;
		}
	}

	void keyboard(const unsigned char key, int, int)
	{
		const float camera_speed = movement_speed;
		float forward_x = look_x - camera_x;
		float forward_z = look_z - camera_z;
		const float forward_length = sqrt(forward_x * forward_x + forward_z * forward_z);
		forward_x /= forward_length;
		forward_z /= forward_length;
		const float strafe_x = forward_z;
		const float strafe_z = -forward_x;
		switch (key)
		{
		case 'w':
			camera_x += forward_x * camera_speed;
			camera_z += forward_z * camera_speed;
			break;
		case 's':
			camera_x -= forward_x * camera_speed;
			camera_z -= forward_z * camera_speed;
			break;
		case 'a':
			camera_x += strafe_x * camera_speed;
			camera_z += strafe_z * camera_speed;
			break;
		case 'd':
			camera_x -= strafe_x * camera_speed;
			camera_z -= strafe_z * camera_speed;
			break;
		case 'q':
			camera_y += camera_speed;
			break;
		case 'e':
			camera_y -= camera_speed;
			break;
		case 'f':
			toggle_fullscreen();
			break;
		case 'i':
			sun_y += sun_movement_speed;
			break;
		case 'k':
			sun_y -= sun_movement_speed;
			break;
		case 'j':
			sun_x -= sun_movement_speed;
			break;
		case 'l':
			sun_x += sun_movement_speed;
			break;
		case 'u':
			sun_z += sun_movement_speed;
			break;
		case 'o':
			sun_z -= sun_movement_speed;
			break;
		case 27:
			glutLeaveMainLoop();
			break;
		default:;
		}
		update_look_at();
		glutPostRedisplay();
	}

	void special_keys(const int key, int, int)
	{
		object& player_car = cars[0];
		switch (key)
		{
		case GLUT_KEY_UP:
			player_car.speed += car_acceleration;
			player_car.speed = std::min(player_car.speed, max_car_speed);
			break;
		case GLUT_KEY_DOWN:
			player_car.speed -= car_acceleration;
			player_car.speed = std::max(player_car.speed, min_car_speed);
			break;
		case GLUT_KEY_LEFT:
			player_car.rotation += car_rotation_speed;
			break;
		case GLUT_KEY_RIGHT:
			player_car.rotation -= car_rotation_speed;
			break;
		default:;
		}
		glutPostRedisplay();
	}

	void mouse_move(const int x, const int y)
	{
		const float x_offset = (static_cast<float>(x) - static_cast<float>(width) / 2.0f) * mouse_sensitivity;
		const float y_offset = (static_cast<float>(height) / 2.0f - static_cast<float>(y)) * mouse_sensitivity;
		yaw += x_offset;
		pitch += y_offset;
		pitch = (pitch > max_pitch) ? max_pitch : ((pitch < min_pitch) ? min_pitch : pitch);
		update_look_at();
		glutWarpPointer(width / 2, height / 2);
		glutPostRedisplay();
	}

	void display()
	{
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glMatrixMode(GL_MODELVIEW);
		glLoadIdentity();
		gluLookAt(camera_x, camera_y, camera_z, look_x, look_y, look_z, 0, 1, 0);
		constexpr GLfloat light_ambient[] = { 1.0f, 1.0f, 1.0f, 1.0f };
		constexpr GLfloat light_diffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
		constexpr GLfloat light_specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
		glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
		glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
		glLightfv(GL_LIGHT0, GL_SPECULAR, light_specular);
		glColor3f(1.0f, 1.0f, 1.0f);
		const GLfloat sun_light_position[] = { sun_x, sun_y, sun_z, 1.0f };
		glLightfv(GL_LIGHT0, GL_POSITION, sun_light_position);
		int light_index = 1;
		for (const auto& obj : static_objects)
		{
			if (obj.is_streetlight)
			{
				const GLfloat light_position[] = { obj.x, obj.y + obj.height, obj.z, 1.0f };
				glLightfv(GL_LIGHT0 + light_index, GL_POSITION, light_position);
				light_index++;
				if (light_index >= 8) break;
			}
		}
		draw_sun();
		draw_ground();
		draw_roads();
		draw_streetlight_bulbs();
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		for (const auto& obj : static_objects)
		{
			project_shadow(obj, sun_x, sun_y, sun_z);
		}
		for (const auto& car : cars)
		{
			project_shadow(car, sun_x, sun_y, sun_z);
		}
		for (const auto& streetlight : static_objects)
		{
			if (streetlight.is_streetlight)
			{
				for (const auto& obj : static_objects)
				{
					project_shadow(obj, streetlight.x, streetlight.y + streetlight.height, streetlight.z);
				}
				for (const auto& car : cars)
				{
					project_shadow(car, streetlight.x, streetlight.y + streetlight.height, streetlight.z);
				}
			}
		}
		glDisable(GL_BLEND);
		draw_skybox();
		for (const auto& obj : static_objects)
		{
			draw_object(obj);
		}
		for (auto& car : cars)
		{
			draw_car(car);
		}
		glutSwapBuffers();
	}

	void reshape(const int w, const int h)
	{
		width = w;
		height = h;
		glViewport(0, 0, w, h);
		glMatrixMode(GL_PROJECTION);
		glLoadIdentity();
		gluPerspective(45.0, static_cast<double>(w) / static_cast<double>(h), 0.1, 200.0);
		glMatrixMode(GL_MODELVIEW);
	}

	void idle()
	{
		for (auto& car : cars)
		{
			update_car(car);
		}
		glutPostRedisplay();
	}
}

int main(int argc, char** argv)
{
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
	glutInitWindowSize(initial_window_width, initial_window_height);
	glutCreateWindow("");
	glewExperimental = GL_TRUE;
	glewInit();
	init_scene();
	glutDisplayFunc(display);
	glutReshapeFunc(reshape);
	glutKeyboardFunc(keyboard);
	glutSpecialFunc(special_keys);
	glutPassiveMotionFunc(mouse_move);
	glutIdleFunc(idle);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_NORMALIZE);
	glEnable(GL_LIGHTING);
	glShadeModel(GL_SMOOTH);
	constexpr GLfloat global_ambient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
	glLightModelfv(GL_LIGHT_MODEL_AMBIENT, global_ambient);
	glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, GL_SEPARATE_SPECULAR_COLOR);
	glutSetCursor(GLUT_CURSOR_NONE);
	glutMainLoop();
	return 0;
}
