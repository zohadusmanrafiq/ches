#include "chess_board.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/global_constants.hpp>

using namespace godot;

void ChessBoard::_bind_methods() {}

ChessBoard::ChessBoard() {
    last_pawn_move_from = Vector2i(-999, -999);
    last_pawn_move_to = Vector2i(-999, -999);
}

ChessBoard::~ChessBoard() {}

void ChessBoard::snap_to_grid(Node3D *node, Vector2i pos, float y_height) {
    node->set_position(Vector3(
        BOARD_ORIGIN.x + pos.x * TILE_SIZE,
        y_height,
        BOARD_ORIGIN.z + pos.y * TILE_SIZE
    ));
}

void ChessBoard::switch_camera() {
    if (current_turn == "white" && white_camera) {
        white_camera->make_current();
        UtilityFunctions::print("Switched to white camera.");
    } else if (current_turn == "black" && black_camera) {
        black_camera->make_current();
        UtilityFunctions::print("Switched to black camera.");
    }
}

bool ChessBoard::is_white_piece(const String &piece) {
    return piece.begins_with("white");
}

void ChessBoard::_ready() {
    UtilityFunctions::print("ChessBoard _ready starting...");

    struct PieceInfo {
        const char* name;
        const char* color;
        const char* type;
        int x, z;
        float y;
    };

    PieceInfo pieces[] = {
              {"whtrkqun",       "white", "rook",   0,  1,  0.204f},
        {"whtkntqun",      "white", "knight", -1, 1,  1.547f},
        {"whtbshpqun",     "white", "bishop", -2, 1,  0.115f},
        {"whtqun",         "white", "queen",  -3, 1,  1.098f},
        {"whtkng",         "white", "king",   -4, 1,  0.133f},
        {"whtbshpkng",     "white", "bishop", -5, 1,  0.115f},
        {"whtkntkng",      "white", "knight", -6, 1,  1.547f},
        {"whtrkkng",       "white", "rook",   -7, 1,  0.204f},
        
               {"whtpwnrkqun",        "white", "pawn",   0,  0,  0.5f},
        {"whtpwnkntqun",        "white", "pawn",   -1, 0,  0.5f},
        {"whtpwnbshpqun",        "white", "pawn",   -2, 0,  0.5f},
        {"whtpwnqun",        "white", "pawn",   -3, 0,  0.5f},
        {"whtpwnkng",        "white", "pawn",   -4, 0,  0.5f},
        {"whtpwnbshpkng",        "white", "pawn",   -5, 0,  0.5f},
        {"whtpwnkntkng",        "white", "pawn",   -6, 0,  0.5f},
        {"whtpwnrkkng",        "white", "pawn",   -7, 0,  0.5f},
        
               {"blkrkqun",       "black", "rook",   0,  -6, 1.083f},
        {"blkkntqun",      "black", "knight", -1, -6, 1.12f},
        {"blkbshpqun",     "black", "bishop", -2, -6, 1.127f},
        {"blkqun",         "black", "queen",  -3, -6, 1.083f},
        {"blkkng",         "black", "king",   -4, -6, 1.12f},
        {"blkbshpkng",     "black", "bishop", -5, -6, 1.127f},
        {"blkkntkng",      "black", "knight", -6, -6, 1.12f},
        {"blkrkkng",       "black", "rook",   -7, -6, 1.083f},
        
               {"blkpwnrkkng",        "black", "pawn",   0,  -5, 0.5f},
        {"blkpwnkntkng",        "black", "pawn",   -1, -5, 0.5f},
        {"blkpwnbshpkng",        "black", "pawn",   -2, -5, 0.5f},
        {"blkpwnkng",        "black", "pawn",   -3, -5, 0.5f},
        {"blkpwnqun",        "black", "pawn",   -4, -5, 0.5f},
        {"blkpwnbshpqun",        "black", "pawn",   -5, -5, 0.5f},
        {"blkpwnkntqun",        "black", "pawn",   -6, -5, 0.5f},
        {"blkpwnrkqun",        "black", "pawn",   -7, -5, 0.5f},
    };

    Node *parent = get_parent();
    if (!parent) {
        UtilityFunctions::print("ERROR: No parent!");
        return;
    }

    
    for (int i = 0; i < parent->get_child_count(); i++) {
        Node *child = parent->get_child(i);
        if (child->get_name() == StringName("whtcam")) {
            white_camera = Object::cast_to<Camera3D>(child);
        }
        if (child->get_name() == StringName("blkcam")) {
            black_camera = Object::cast_to<Camera3D>(child);
        }
    }

    UtilityFunctions::print("white_camera found: ", white_camera != nullptr);
    UtilityFunctions::print("black_camera found: ", black_camera != nullptr);

    if (white_camera) white_camera->make_current();

       int count = 0;
    int total = sizeof(pieces) / sizeof(pieces[0]);
    
    for (int idx = 0; idx < total; idx++) {
        auto &p = pieces[idx];
        Node3D *node = nullptr;
        
        for (int i = 0; i < parent->get_child_count(); i++) {
            Node *child = parent->get_child(i);
            if (child->get_name() == StringName(p.name)) {
                node = Object::cast_to<Node3D>(child);
                break;
            }
        }
        
        if (!node) {
            UtilityFunctions::print("WARNING: Piece not found: '", p.name, "'");
            continue;
        }
        
        Vector2i pos(p.x, p.z);
        String piece_key = String(p.color) + "_" + String(p.type);
        board[pos] = piece_key;
        piece_nodes[pos] = node;
        snap_to_grid(node, pos, p.y);
        count++;
    }

    pieces_registered = true;
    UtilityFunctions::print("Setup complete: ", count, "/", total, " pieces registered.");
}

void ChessBoard::_input(const Ref<InputEvent> &event) {
    if (!pieces_registered) return;
    Ref<InputEventMouseButton> mb = event;
    if (mb.is_valid() && mb->is_pressed() && mb->get_button_index() == MOUSE_BUTTON_LEFT) {
        Vector2i grid_pos = screen_to_grid(mb->get_position());
        handle_click(grid_pos);
    }
}

void ChessBoard::_process(double delta) {
    if (camera_delay_timer > 0) {
        camera_delay_timer -= delta;
        if (camera_delay_timer <= 0) {
            switch_camera();
            camera_delay_timer = 0;
        }
    }
}

Vector2i ChessBoard::screen_to_grid(Vector2 screen_pos) {
    Camera3D *camera = get_viewport()->get_camera_3d();
    if (!camera) return Vector2i(-999, -999);
    
    Vector3 ray_origin = camera->project_ray_origin(screen_pos);
    Vector3 ray_dir = camera->project_ray_normal(screen_pos);
    
    if (ray_dir.y == 0) return Vector2i(-999, -999);
    
    float t = -ray_origin.y / ray_dir.y;
    Vector3 hit_point = ray_origin + ray_dir * t;
    
    int grid_x = Math::round((hit_point.x - BOARD_ORIGIN.x) / TILE_SIZE);
    int grid_z = Math::round((hit_point.z - BOARD_ORIGIN.z) / TILE_SIZE);
    
    return Vector2i(grid_x, grid_z);
}

void ChessBoard::handle_click(Vector2i pos) {
    UtilityFunctions::print("Clicked: ", pos);
    
    if (!has_selection) {
        
        if (board.has(pos)) {
            String piece = board[pos];
            bool is_white = is_white_piece(piece);
            bool is_white_turn = (current_turn == "white");
            
            if (is_white == is_white_turn) {
                selected_pos = pos;
                has_selection = true;
                UtilityFunctions::print("Selected: ", piece, " at ", pos);
            }
        }
    } else {
               if (pos == selected_pos) {
            has_selection = false;
            UtilityFunctions::print("Deselected.");
            return;
        }
        
        if (is_legal_move(selected_pos, pos)) {
            String moving_piece = board[selected_pos];
            String captured_piece = board.has(pos) ? board[pos] : "";
            Node3D *moving_node = piece_nodes[selected_pos];
            Node3D *captured_node = board.has(pos) ? piece_nodes[pos] : nullptr;

                       board[pos] = moving_piece;
            board.erase(selected_pos);
            piece_nodes[pos] = moving_node;
            piece_nodes.erase(selected_pos);

                       bool in_check = is_in_check(current_turn);

                        board[selected_pos] = moving_piece;
            board.erase(pos);
            piece_nodes[selected_pos] = moving_node;
            piece_nodes.erase(pos);
            if (captured_piece != "") {
                board[pos] = captured_piece;
                piece_nodes[pos] = captured_node;
            }

            if (in_check) {
                UtilityFunctions::print("Move leaves king in check!");
            } else {
                
                move_piece(selected_pos, pos);
                
                // Track pawn double-steps for en passant
                if (moving_piece.ends_with("pawn")) {
                    if (Math::abs(pos.y - selected_pos.y) == 2) {
                        last_pawn_move_from = selected_pos;
                        last_pawn_move_to = pos;
                    } else {
                        last_pawn_move_from = Vector2i(-999, -999);
                        last_pawn_move_to = Vector2i(-999, -999);
                    }
                } else {
                    last_pawn_move_from = Vector2i(-999, -999);
                    last_pawn_move_to = Vector2i(-999, -999);
                }
                
                current_turn = (current_turn == "white") ? "black" : "white";
                UtilityFunctions::print("Turn: ", current_turn);
                            }
        } else {
            UtilityFunctions::print("Illegal move.");
        }
        has_selection = false;
    }
}

bool ChessBoard::is_legal_move(Vector2i from, Vector2i to) {
    if (!board.has(from)) return false;
    if (from == to) return false;
    
    
    if (board.has(to)) {
        bool from_white = is_white_piece(board[from]);
        bool to_white = is_white_piece(board[to]);
        if (from_white == to_white) return false;
    }
    
    String piece = board[from];
    
    if (piece.ends_with("pawn"))   return is_legal_pawn_move(from, to);
    if (piece.ends_with("knight")) return is_legal_knight_move(from, to);
    if (piece.ends_with("rook"))   return is_legal_rook_move(from, to);
    if (piece.ends_with("bishop")) return is_legal_bishop_move(from, to);
    if (piece.ends_with("queen"))  return is_legal_queen_move(from, to);
    if (piece.ends_with("king"))   return is_legal_king_move(from, to);
    
    return false;
}

bool ChessBoard::is_legal_pawn_move(Vector2i from, Vector2i to) {
    String pawn = board[from];
    bool is_white = is_white_piece(pawn);
    int direction = is_white ? -1 : 1;  // white moves down (negative z), black moves up (positive z)
    
        if (to.x == from.x && to.y == from.y + direction) {
        return !board.has(to);  // Must be empty
    }
    
        if (to.x == from.x && to.y == from.y + 2 * direction) {
        int start_row = is_white ? 0 : -5;
        if (from.y != start_row) return false;  // Only from starting position
        
               Vector2i middle = Vector2i(from.x, from.y + direction);
        return !board.has(middle) && !board.has(to);
    }
    
        if (Math::abs(to.x - from.x) == 1 && to.y == from.y + direction) {
        if (board.has(to)) {
            // Regular capture
            return is_white_piece(board[to]) != is_white;
        }
                Vector2i en_passant_victim = Vector2i(to.x, from.y);
        if (en_passant_victim == last_pawn_move_to && 
            board.has(en_passant_victim) &&
            board[en_passant_victim].ends_with("pawn")) {
            return is_white_piece(board[en_passant_victim]) != is_white;
        }
    }
    
    return false;
}

bool ChessBoard::is_legal_knight_move(Vector2i from, Vector2i to) {
    int dr = Math::abs(to.x - from.x);
    int dc = Math::abs(to.y - from.y);
    return (dr == 1 && dc == 2) || (dr == 2 && dc == 1);
}

bool ChessBoard::is_path_clear(Vector2i from, Vector2i to) {
    int dx = (to.x == from.x) ? 0 : (to.x > from.x ? 1 : -1);
    int dy = (to.y == from.y) ? 0 : (to.y > from.y ? 1 : -1);
    
    Vector2i current = from + Vector2i(dx, dy);
    while (current != to) {
        if (board.has(current)) return false;
        current += Vector2i(dx, dy);
    }
    return true;
}

bool ChessBoard::is_legal_rook_move(Vector2i from, Vector2i to) {
    if (from.x != to.x && from.y != to.y) return false;
    return is_path_clear(from, to);
}

bool ChessBoard::is_legal_bishop_move(Vector2i from, Vector2i to) {
    int dr = Math::abs(to.x - from.x);
    int dc = Math::abs(to.y - from.y);
    if (dr != dc) return false;
    return is_path_clear(from, to);
}

bool ChessBoard::is_legal_queen_move(Vector2i from, Vector2i to) {
    return is_legal_rook_move(from, to) || is_legal_bishop_move(from, to);
}

bool ChessBoard::is_legal_king_move(Vector2i from, Vector2i to) {
    int dr = Math::abs(to.x - from.x);
    int dc = Math::abs(to.y - from.y);
    return dr <= 1 && dc <= 1 && (dr + dc > 0);
}

bool ChessBoard::is_in_check(String color) {
    Vector2i king_pos = Vector2i(-999, -999);
    String king_entry = color + "_king";
    
       for (const KeyValue<Vector2i, String> &entry : board) {
        if (entry.value == king_entry) {
            king_pos = entry.key;
            break;
        }
    }
    
    if (king_pos == Vector2i(-999, -999)) return false;
    
    
    String opponent = (color == "white") ? "black" : "white";
    for (const KeyValue<Vector2i, String> &entry : board) {
        if (!entry.value.begins_with(opponent)) continue;
        if (is_legal_move(entry.key, king_pos)) return true;
    }
    
    return false;
}

void ChessBoard::move_piece(Vector2i from, Vector2i to) {
    
    if (!piece_nodes.has(from)) {
        UtilityFunctions::print("ERROR: No piece node at from position!");
        return;
    }
    
    Node3D *node = piece_nodes[from];
    
        if (board.has(to)) {
        piece_nodes[to]->queue_free();
        UtilityFunctions::print("Captured: ", board[to]);
        piece_nodes.erase(to);
        board.erase(to);
    }
    
       String moving_piece = board[from];
    if (moving_piece.ends_with("pawn") && to.x != from.x) {
        Vector2i en_passant_victim = Vector2i(to.x, from.y);
        if (en_passant_victim == last_pawn_move_to &&
            board.has(en_passant_victim) &&
            board[en_passant_victim].ends_with("pawn")) {
            if (piece_nodes.has(en_passant_victim)) {
                piece_nodes[en_passant_victim]->queue_free();
                UtilityFunctions::print("En passant capture: ", board[en_passant_victim]);
                piece_nodes.erase(en_passant_victim);
                board.erase(en_passant_victim);
            }
        }
    }
    
       float y = node->get_position().y;
    snap_to_grid(node, to, y);
    piece_nodes[to] = node;
    piece_nodes.erase(from);
    board[to] = board[from];
    board.erase(from);
    
        String moved_piece = board[to];
    if (moved_piece.ends_with("pawn")) {
        bool is_white = is_white_piece(moved_piece);
        int promotion_row = is_white ? -6 : 1;  
        
        if (to.y == promotion_row) {
            board[to] = is_white ? "white_queen" : "black_queen";
            UtilityFunctions::print("Pawn promoted to queen at ", to);
        }
    }

    camera_delay_timer = 2.0;
    
    check_win();
}

void ChessBoard::check_pawn_promotion(Vector2i pos) {
    
}

void ChessBoard::check_win() {
    bool white_king = false;
    bool black_king = false;
    
    for (const KeyValue<Vector2i, String> &entry : board) {
        if (entry.value == "white_king") white_king = true;
        if (entry.value == "black_king") black_king = true;
    }
    
    if (!white_king) {
        UtilityFunctions::print("BLACK WINS!");
    } else if (!black_king) {
        UtilityFunctions::print("WHITE WINS!");
    }
}