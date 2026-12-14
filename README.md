## json.h

JSON parser & builder (`Object` tree, `HashMap`, and `List`).

#### Quick Example

```c
#define JSON_IMPLEMENTATION
#include "json.h"
#include <stdio.h>

int main(void) {
    Object *root = parse_json_file("config.json");
    if (!root || !is_map(root)) {
        return 1;
    }

    if (object_has_key(root, "port")) {
        Object *port = object_get(root, "port");
        if (is_number(port)) {
            print_object(port, NULL);
            printf("\n");
        }
    }

    Format fmt = { .spaces_for_tabs = true, .tab_size = 2 };
    write_json_object_file(root, "out.json", &fmt);
    return 0;
}
```

#### Building with List & HashMap

```C
List *tags = new_list(4);
list_append(tags, string_object("c"));
list_append(tags, string_object("json"));

HashMap *meta = new_hashmap(4);
map_put(meta, "is single header", boolean_object(true));
map_put(meta, "tags", list_object(tags));

char *json = object_to_string(map_object(meta), NULL, NULL);
printf("%s\n", json);

// output :
// {
//     "is single header": true,
//     "tags": [
//         "c",
//         "json"
//     ]
// }

```
