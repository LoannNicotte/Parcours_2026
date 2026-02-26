type binTree = Nil | Node of int * binTree * binTree

let rec add tree v =
  match tree with
  | Nil -> Node (v, Nil, Nil)
  | Node (x, left, right) ->
      if v < x then Node (x, add left v, right)
      else if v > x then Node (x, left, add right v)
      else tree

let sort_list l =
    let rec to_tree tree list =
      match list with
      |[] -> tree
      |h::t -> to_tree (add tree h) t
    in
    let rec to_list tree =
      match tree with
      |Nil -> []
      |Node (x, left, right) -> to_list left @ [x] @ to_list right
    in
    to_list (to_tree Nil l)

let print_list l =
    let rec aux list =
        match list with
        |[] -> ()
        |h::t -> print_endline (string_of_int h); aux t
    in
    aux l

let _a = print_list (sort_list [5; 3; 8; 1; 4])