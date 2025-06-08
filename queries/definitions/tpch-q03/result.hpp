std::vector<string> expected_o_shippriority = { "0", "0", "0", "0", "0", "0", "0", "0", "0", "0" };
std::vector<string> expected_o_orderdate = { "1995-03-05", "1995-03-04", "1995-02-19", "1995-03-09", "1995-02-26", "1995-03-12", "1995-03-13", "1995-02-22", "1995-03-05", "1995-03-13" };
std::vector<string> expected_revenue = { "406181.0111", "405838.6989", "390324.0610", "384537.9359", "378673.0558", "378376.7952", "375153.9215", "373133.3094", "371407.4595", "367371.1452" };
std::vector<string> expected_l_orderkey = { "2456423", "3459808", "492164", "1188320", "2435712", "4878020", "5521732", "2628192", "993600", "2300070" };
std::unordered_map<std::string, std::vector<std::string>> expectedValues { { "o_shippriority", expected_o_shippriority }, { "o_orderdate", expected_o_orderdate }, { "revenue", expected_revenue }, { "l_orderkey", expected_l_orderkey } };
