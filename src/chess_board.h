#ifndef CHESS_BOARD_H
#define CHESS_BOARD_H
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/templates/hash_map.hpp>
namespace godot {
class ChessBoard : public Node3D {
    GDCLASS(ChessBoard, Node3D)
private:
    HashMap<Vector2i, String> board;
    HashMap<Vector2i, Node3D*> piece_nodes;
    bool has_selection = false;
    Vector2i selected_pos;
    String current_turn = "white";
    bool pieces_registered = false;
    Camera3D *white_camera = nullptr;
    Camera3D *black_camera = nullptr;
    
    // Track pawn double-step for en passant
    Vector2i last_pawn_move_from;
    Vector2i last_pawn_move_to;
    
    // Camera delay timer
    double camera_delay_timer = 0.0;
    
    const float TILE_SIZE = 2.0;
    const Vector3 BOARD_ORIGIN = Vector3(13.93, 0, -2.21);
    
protected:
    static void _bind_methods();
public:
    ChessBoard();
    ~ChessBoard();
    void _ready() override;
    void _input(const Ref<InputEvent> &event) override;
    void _process(double delta) override;
    
    void snap_to_grid(Node3D *node, Vector2i pos, float y_height);
    Vector2i screen_to_grid(Vector2 screen_pos);
    void handle_click(Vector2i pos);
    bool is_legal_move(Vector2i from, Vector2i to);
    
    // Piece-specific move validation
    bool is_legal_pawn_move(Vector2i from, Vector2i to);
    bool is_legal_knight_move(Vector2i from, Vector2i to);
    bool is_legal_rook_move(Vector2i from, Vector2i to);
    bool is_legal_bishop_move(Vector2i from, Vector2i to);
    bool is_legal_queen_move(Vector2i from, Vector2i to);
    bool is_legal_king_move(Vector2i from, Vector2i to);
    
    // Helper functions
    bool is_path_clear(Vector2i from, Vector2i to);
    bool is_in_check(String color);
    bool is_white_piece(const String &piece);
    
    // Movement execution
    void move_piece(Vector2i from, Vector2i to);
    void check_pawn_promotion(Vector2i pos);
    void check_win();
    void switch_camera();
};
}
#endif