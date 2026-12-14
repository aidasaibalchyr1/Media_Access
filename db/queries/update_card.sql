UPDATE cards SET number_cipher = decode($2,'hex'), name_cipher = decode($3,'hex'), date_cipher = decode($4,'hex'), level = $5, type_id = $6, place_id = $7, status_id = $8
WHERE number_tag = decode($1,'hex') AND level <= $9 RETURNING id;
