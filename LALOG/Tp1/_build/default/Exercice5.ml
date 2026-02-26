let rec last l =
  match l with
  | [] -> raise (Invalid_argument "last")
  | hd :: tl -> match tl with
    | [] -> hd
    | _ -> last tl