#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "objloader.h"

#include "textures.h"

// known limitation: does not support negative indices for faces


// DO NOT CALL EXCEPT FROM PARSE_OBJ; MEMORY LEAK
char* load_file(char* fp, size_t* sizePtr) {
    FILE* file = fopen(fp, "rb");
    if (file == nullptr) {
        fprintf(stderr, "Cant open %s: %s\n", fp, strerror(errno));
        exit(1);
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        fprintf(stderr, "Cant seek %s: %s\n", fp, strerror(errno));
        fclose(file);
        exit(1);
    }

    const long size = ftell(file);
    if (size < 0) {
        fprintf(stderr, "Cant seek %s: %s\n", fp, strerror(errno));
        fclose(file);
        exit(1);
    }

    rewind(file); // head to start

    char* content = malloc((size_t) size + 1);
    if (content == nullptr) {
        fprintf(stderr, "Cant allocate memory: %s\n", strerror(errno));
        fclose(file);
        exit(1);
    }

    const size_t nsize = fread(content, 1, (size_t) size, file);

    if (nsize != size) {
        fprintf(stderr, "Only read %zu/%zu bytes\n", nsize, (size_t) size);
        fclose(file);
        exit(1);
    }

    content[nsize] = '\0';
    *sizePtr = nsize;

    fclose(file);
    return content;
}

void reserve_pos(ObjMesh* mesh) {
    if (mesh->pos_count == mesh->pos_cap) {
        // positions filled up, need more space
        mesh->pos_cap = mesh->pos_cap ? mesh->pos_cap * 2 : 64;
        mesh->positions = realloc(mesh->positions, mesh->pos_cap * sizeof(Vec4));
        if (mesh->positions == nullptr) {
            // failed realloc
            fprintf(stderr, "Cant reallocate memory for positions\n");
            exit(1);
        }
    }
}

void reserve_tex(ObjMesh* mesh) {
    if (mesh->tex_cap == mesh->tex_count) {
        // positions filled up, need more space
        mesh->tex_cap = mesh->tex_cap ? mesh->tex_cap * 2 : 64;
        mesh->textureCoords = realloc(mesh->textureCoords, mesh->tex_cap * sizeof(Vec3));
        if (mesh->textureCoords == nullptr) {
            // failed realloc
            fprintf(stderr, "Cant reallocate memory for texture coordinates\n");
            exit(1);
        }
    }
}

void reserve_norm(ObjMesh* mesh) {
    if (mesh->norm_count == mesh->norm_cap) {
        // positions filled up, need more space
        mesh->norm_cap = mesh->norm_cap ? mesh->norm_cap * 2 : 64;
        mesh->normals = realloc(mesh->normals, mesh->norm_cap * sizeof(Vec3));
        if (mesh->normals == nullptr) {
            // failed realloc
            fprintf(stderr, "Cant reallocate memory for normals\n");
            exit(1);
        }
    }
}

void reserve_tri(ObjMesh* mesh) {
    if (mesh->tri_count == mesh->tri_cap) {
        // positions filled up, need more space
        mesh->tri_cap = mesh->tri_cap ? mesh->tri_cap * 2 : 64;
        mesh->triangles = realloc(mesh->triangles, mesh->tri_cap * sizeof(FaceIndex));
        if (mesh->triangles == nullptr) {
            // failed realloc
            fprintf(stderr, "Cant reallocate memory for triangles\n");
            exit(1);
        }
    }
}

void parse_vertex(char* current, ObjMesh* mesh, const long long remaining) {
    // v 1 1 0 [1]
    // v 0.5 -0.5 [0.25]

    const char* nextLine = memchr(current, '\n', remaining); // we can always assume there's a next line
    Vec4 v = { 0 };

    // strtof jumps to end of next whitespace
    v.x = strtof(current, &current);
    v.y = strtof(current, &current);
    v.z = strtof(current, &current);

    const char c = *current;
    if (current < nextLine && (isdigit(c) || c == '-' || c == '+' || c == '.')) {
        v.w = strtof(current, &current);
    } else {
        v.w = 1.0f; //default
    }

    mesh->positions[mesh->pos_count] = v;
    mesh->pos_count++;
}

void parse_tex(char* current, ObjMesh* mesh, long long remaining) {
    // vt 0.500 [0] [0]
    // vt 0.500 1 1

    const char* nextLine = memchr(current, '\n', remaining); // we can always assume there's a next line
    Vec3 vec = { 0 };
    vec.x = strtof(current, &current);

    current += strspn(current, " ");
    if (current < nextLine && (isdigit(*current) || *current == '-' || *current == '+' || *current == '.')) {
        vec.y = strtof(current, &current);
    } else {
        vec.y = 0.0f; //default
    }

    current += strspn(current, " ");
    if (current < nextLine && (isdigit(*current) || *current == '-' || *current == '+' || *current == '.')) {
        vec.z = strtof(current, &current);
    } else {
        vec.z = 0.0f; //default
    }

    mesh->textureCoords[mesh->tex_count] = vec;
    mesh->tex_count++;
}

void parse_normal(char* current, ObjMesh* mesh, long long remaining) {
    // vn 0.707 0.00 0.707

    Vec3 vec = { 0 };
    vec.x = strtof(current, &current);
    vec.y = strtof(current, &current);
    vec.z = strtof(current, &current);
    mesh->normals[mesh->norm_count] = vec;
    mesh->norm_count++;
}

void parse_face(char* current, ObjMesh* mesh, const long long remaining) {
    const char* nextLine = memchr(current, '\n', remaining); // we can always assume there's a next line

    uint16_t corner_length = 16;
    uint16_t corner_count = 0;
    FaceIndex* corners = malloc(corner_length * sizeof(FaceIndex));

    if (corners == nullptr) {
        fprintf(stderr, "Error allocating memory for corners: %s", strerror(errno));
    }

    while (current < nextLine) {
        if (corner_count >= corner_length) {
            corner_length *= 2;
            corners = realloc(corners, corner_length * sizeof(FaceIndex));
            if (corners == nullptr) {
                fprintf(stderr, "Error reallocing for faces: %s", strerror(errno));
                exit(1);
            }
        }

        current += strspn(current, " "); // find index of next space
        if (current >= nextLine) break;
        const size_t length = strcspn(current, " \n");

        // token: current -> current+length
        const char* tokenEnd = current + length;
        const char* slash_one = memchr(current, '/', length);
        const char* slash_two = nullptr;

        if (slash_one != nullptr) {
            slash_two = memchr(slash_one + 1, '/', tokenEnd - slash_one + 1);
        }

        // get token indicies
        const char* v_start = current;
        const char* v_end = slash_one ? slash_one : tokenEnd; // fallback to tokenEnd if no slash specified
        const char* vt_start = slash_one ? slash_one + 1 : nullptr;
        const char* vt_end = slash_one ? (slash_two ? slash_two : tokenEnd) : nullptr;
        const char* vn_start = slash_two ? slash_two + 1 : nullptr;
        const char* vn_end = slash_two ? tokenEnd : nullptr;

        int32_t face_v = 0;
        int32_t face_vt = 0;
        int32_t face_vn = 0;

        if (v_end > v_start) {
            face_v = (int32_t) strtol(v_start, nullptr, 10); // 10 = base10
            if (face_v < 0) printf("negative integer for face_v");
        }
        if (vt_start != nullptr && vt_end > vt_start) {
            face_vt = (int32_t) strtol(vt_start, nullptr, 10);
            if (face_vt < 0) printf("negative integer for face_vt");
        }
        if (vn_start != nullptr && vn_end > vn_start) {
            face_vn = (int32_t) strtol(vn_start, nullptr, 10);
            if (face_vn < 0) printf("negative integer for face_vn");
        }

        corners[corner_count++] = (FaceIndex){ face_v, face_vt, face_vn };
        current += length;
    }

    if (corner_count > 3) {
        fprintf(stderr, "The .obj file is supposed to be triangulated already.");
        exit(1);
    }

    // faces parsed, insert triangles into mesh; start at 1 due to multiple faces/line
    for (int i = 1; i + 1 < corner_count; i++) {
        reserve_tri(mesh);
        mesh->triangles[mesh->tri_count++] = corners[0];
        reserve_tri(mesh);
        mesh->triangles[mesh->tri_count++] = corners[i];
        reserve_tri(mesh);
        mesh->triangles[mesh->tri_count++] = corners[i + 1];
    }

    free(corners);
}

// free all data
void free_mesh(ObjMesh* mesh) {
    free(mesh->positions);
    free(mesh->textureCoords);
    free(mesh->normals);
    free(mesh->triangles);

    // replace with empty
    *mesh = (ObjMesh){ 0 };
}

void free_model(Model* model) {
    free_mesh(&model->mesh);
    free_texture(&model->diffuse);
}

Model parse_obj_file(char* fp) {
    /*
     * v: vertices
     * vt: texture coordinates, irrelevant
     * vn: normal direction
     * f: face; if more than 3 the triangles are first and each pair of adjacent to other
     * e.g. f 2 3 5 7 11, would be f 2 3 5, f 2 5 7, f 2 7 11
     *
     * index spiecifers have 3 parts by slashes
     * 1. 1-based index of which v line comes from
     * 2. 1-based index of which vt line comes from
     * 3. 1-based index of which vn line the normal comes from
     *
     * 2/3 can be omitted, ints can be omitted and just replaced by slash, i.e. 1//1, //1 or just 1.
     *
     * returns an object mesh file
     *
     * a face consists of one pair each, vn is the vector originating in v. vt is its texture
     */

    size_t size;
    char* content = load_file(fp, &size);

    ObjMesh mesh = { 0 };
    char* current = content; // current address
    const char* end = content + size; // end address

    while (current < end) {
        const long long remaining = end - current;
        char* line_end = memchr(current, '\n', remaining);
        if (!line_end) {
            line_end = content + size;
        }

        switch (current[0]) {
            case 'v':
                if (current[1] == ' ') {
                    // v
                    reserve_pos(&mesh);
                    parse_vertex(current + 2, &mesh, remaining);
                } else if (current[1] == 't') {
                    // vt
                    reserve_tex(&mesh);
                    parse_tex(current + 2, &mesh, remaining);
                } else if (current[1] == 'n') {
                    // vn
                    reserve_norm(&mesh);
                    parse_normal(current + 2, &mesh, remaining);
                }
                break;
            case 'f':
                if (current[1] == ' ') {
                    // f
                    parse_face(current + 2, &mesh, remaining);
                }
                break;
            default:
                break;
        }

        current = line_end + 1;
    }

    // infer texture based on model fp
    Texture tex = { 0 };
    const size_t fplen = strlen(fp);
    char diffuse_fp[fplen + 9]; // _diffuse.tga is 12 - 4 for .obj + null term

    strncpy(diffuse_fp, fp, fplen - 4); // remove .obj
    diffuse_fp[fplen - 4] = '\0'; // null terminator
    strcat(diffuse_fp, "_diffuse.tga");

    load_tex(diffuse_fp, &tex);
    // printf("%d %d\n", tex.w, tex.h);

    free(content);

    Model m = {
        .diffuse = tex,
        .mesh = mesh
    };
    return m;
}
