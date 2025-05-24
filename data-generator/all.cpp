#include "csv.hpp"
#include "pqlite-reader.hpp"
#include "table-reader.hpp"
#include "tpch.hpp"

#include <iostream>
#include <array>
#include <filesystem>
#include <string_view>

using namespace p2c;
namespace fs = std::filesystem;

void output_columnfiles(const std::string &outdir, const fs::path &iprefix);
void output_pqlite(const std::string &outdir, const fs::path &iprefix);

int main(int argc, char *argv[]) {
  // takes two arguments: the directory containing all database tables
  if (argc < 3) {
    std::cerr << "Usage: " << argv[0] << " <input-dir> <mode:[columnfiles|pqlite]> <output='output'>" << std::endl;
    return 1;
  }
  bool pqlite = std::string_view(argv[2]) == "pqlite";
  std::string out = argc > 3 ? argv[3] : "output";
  fs::path iprefix(argv[1]);
  if (pqlite) {
    output_pqlite(out, iprefix);
  } else {
    output_columnfiles(out, iprefix);
  }
  return 0;
}

void output_columnfiles(const std::string &outdir, const fs::path &iprefix) {
  // orders
  {
    orders::reader reader(outdir + "/orders/", (iprefix / "orders.tbl").c_str(), orders_c.data());
    auto rows = reader.read();
    std::cout << "read " << rows << " rows for orders" << std::endl;
  }
  // nation
  {
    nation::reader reader(outdir + "/nation/", (iprefix / "nation.tbl").c_str(), nation_c.data());
    auto rows = reader.read();
    std::cout << "read " << rows << " rows for nation" << std::endl;
  }
  // customer
  {
    customer::reader reader(outdir + "/customer/", (iprefix / "customer.tbl").c_str(), customer_c.data());
    auto rows = reader.read();
    std::cout << "read " << rows << " rows for customer" << std::endl;
  }
  // lineitem
  {
    lineitem::reader reader(outdir + "/lineitem/", (iprefix / "lineitem.tbl").c_str(), lineitem_c.data());
    auto rows = reader.read();
    std::cout << "read " << rows << " rows for lineitem" << std::endl;
  }
  // part
  {
    part::reader reader(outdir + "/part/", (iprefix / "part.tbl").c_str(), part_c.data());
    auto rows = reader.read();
    std::cout << "read " << rows << " rows for part" << std::endl;
  }
  // partsupp
  {
    partsupp::reader reader(outdir + "/partsupp/", (iprefix / "partsupp.tbl").c_str(), partsupp_c.data());
    auto rows = reader.read();
    std::cout << "read " << rows << " rows for partsupp" << std::endl;
  }
  // region
  {
    region::reader reader(outdir + "/region/", (iprefix / "region.tbl").c_str(), region_c.data());
    auto rows = reader.read();
    std::cout << "read " << rows << " rows for region" << std::endl;
  }
  // supplier
  {
    supplier::reader reader(outdir + "/supplier/", (iprefix / "supplier.tbl").c_str(), supplier_c.data());
    auto rows = reader.read();
    std::cout << "read " << rows << " rows for supplier" << std::endl;
  }
}

void output_pqlite(const std::string& outdir, const fs::path& iprefix) {
  fs::create_directories(outdir);
  // orders
  {
    using reader = orders::forward_columns<PQLiteTableReader>;
    reader conv(outdir + "/orders.pqlite", (iprefix / "orders.tbl").c_str(), std::span(orders_c));
    auto rows = conv.read();
    std::cout << "read " << rows << " rows for orders" << std::endl;
  }
  // nation
  {
    using reader = nation::forward_columns<PQLiteTableReader>;
    reader conv(outdir + "/nation.pqlite", (iprefix / "nation.tbl").c_str(), std::span(nation_c));
    auto rows = conv.read();
    std::cout << "read " << rows << " rows for nation" << std::endl;
  }
  // customer
  {
    using reader = customer::forward_columns<PQLiteTableReader>;
    reader conv(outdir + "/customer.pqlite", (iprefix / "customer.tbl").c_str(), std::span(customer_c));
    auto rows = conv.read();
    std::cout << "read " << rows << " rows for customer" << std::endl;
  }
  // lineitem
  {
    using reader = lineitem::forward_columns<PQLiteTableReader>;
    reader conv(outdir + "/lineitem.pqlite", (iprefix / "lineitem.tbl").c_str(), std::span(lineitem_c));
    auto rows = conv.read();
    std::cout << "read " << rows << " rows for lineitem" << std::endl;
  }
  // part
  {
    using reader = part::forward_columns<PQLiteTableReader>;
    reader conv(outdir + "/part.pqlite", (iprefix / "part.tbl").c_str(), std::span(part_c));
    auto rows = conv.read();
    std::cout << "read " << rows << " rows for part" << std::endl;
  }
  // partsupp
  {
    using reader = partsupp::forward_columns<PQLiteTableReader>;
    reader conv(outdir + "/partsupp.pqlite", (iprefix / "partsupp.tbl").c_str(), std::span(partsupp_c));
    auto rows = conv.read();
    std::cout << "read " << rows << " rows for partsupp" << std::endl;
  }
  // region
  {
    using reader = region::forward_columns<PQLiteTableReader>;
    reader conv(outdir + "/region.pqlite", (iprefix / "region.tbl").c_str(), std::span(region_c));
    auto rows = conv.read();
    std::cout << "read " << rows << " rows for region" << std::endl;
  }
  // supplier
  {
    using reader = supplier::forward_columns<PQLiteTableReader>;
    reader conv(outdir + "/supplier.pqlite", (iprefix / "supplier.tbl").c_str(), std::span(supplier_c));
    auto rows = conv.read();
    std::cout << "read " << rows << " rows for supplier" << std::endl;
  }
}
