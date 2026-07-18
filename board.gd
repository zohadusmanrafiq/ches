extends Node3D

const TILE_SIZE = 2.0
const BOARD_ORIGIN = Vector3(13.93, 0, -2.21)  # position of your first knight's square (adjust if needed)

func _input(event):
	if event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
		var grid_pos = screen_to_grid(event.position)
		if grid_pos != null:
			print("Clicked square: ", grid_pos)

func screen_to_grid(screen_pos: Vector2):
	var camera = $Camera3D
	var ray_origin = camera.project_ray_origin(screen_pos)
	var ray_dir = camera.project_ray_normal(screen_pos)

	if ray_dir.y == 0:
		return null
	var t = -ray_origin.y / ray_dir.y
	var hit_point = ray_origin + ray_dir * t

	var grid_x = round((hit_point.x - BOARD_ORIGIN.x) / TILE_SIZE)
	var grid_z = round((hit_point.z - BOARD_ORIGIN.z) / TILE_SIZE)

	return Vector2i(grid_x, grid_z)
